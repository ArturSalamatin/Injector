/**
 * @file WellRateControlSolver.hpp
 * @brief Полностью неявный решатель задачи фильтрации с управлением по расходу на забое скважины.
 * @details Расширяет логику Solver/FullImplicit/Solver.hpp введением дополнительного неизвестного —
 *          забойного давления P_bot. Управление осуществляется по заданному расходу через
 *          индекс продуктивности скважины (PI). Исходно является копией Solver.hpp
 *          с добавлением блока уравнения для P_bot.
 *
 * @author Arthur Salamatin
 * @date 2026-01-28
 */

#pragma once

#include <vector>
#include <array>
#include <tuple>
#include <cassert>
#include <type_traits>

#include <Eigen/Dense>
#include <Eigen/Core>
#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids1D.hpp>

#include <Injector/Solver/CapacityTerm.hpp>
#include <Injector/Solver/SplittingMethod/SplitX.hpp>
#include <Injector/Solver/SplittingMethod/SplitY.hpp>
#include <Injector/Solver/EquationView.hpp>

#include <Injector/Model/Well/WellBottomHoleRateControl.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace FullImplicit
        {
            /**
             * @brief Полностью неявный решатель задачи фильтрации с управлением по расходу скважины.
             * @details Матрица СЛАУ расширена на одну строку и один столбец для неизвестного
             *          забойного давления P_bot. Уравнение баланса притока задаётся через
             *          индекс продуктивности скважины.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @tparam Capacity_t Тип ёмкостного коэффициента с методом values().
             * @tparam ConvectionTermFactory_t Тип фабрики конвективного поля (не используется, передаётся для совместимости).
             * @tparam BC_t Тип объекта граничных условий.
             * @tparam Well_t Тип объекта скважины с полями PI, fluid, history.
             */
            template <
                typename Grid2D_t,
                typename Capacity_t,
                typename ConvectionTermFactory_t,
                typename BC_t,
                typename Well_t>
            struct WellRateControlSolver
            {
                /** @brief Тип неизменяемого вектора правой части. */
                using cRHS_t = const Eigen::VectorX<RealType>;
                /** @brief Тип вектора правой части СЛАУ. */
                using RHS_t = Eigen::VectorX<RealType>;

                /**
                 * @brief Конструктор решателя с управлением по расходу.
                 * @tparam LaplaceFactor_t Тип лапласова коэффициента.
                 * @param laplace_factor Лапласов коэффициент на гранях контрольных объёмов.
                 * @param grid Указатель на двумерную расчётную сетку.
                 * @param time_factor Ёмкостной коэффициент уравнения.
                 * @param convection_factory Указатель на фабрику конвективного поля (не используется).
                 * @param initial_state Начальное состояние поля давления.
                 * @param bc Объект граничных условий.
                 * @param well Объект скважины с индексом продуктивности и историей расходов.
                 * @param initial_moment Начальный момент времени.
                 * @param P_bot_init Начальное значение забойного давления.
                 */
                template <
                    typename LaplaceFactor_t>
                WellRateControlSolver(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid2D_t> grid,
                    const Capacity_t &time_factor,
                    ptr<ConvectionTermFactory_t> /*convection_factory*/,
                    const State::State2D &initial_state,
                    const BC_t &bc,
                    const Well_t &well,
                    const RealType initial_moment,
                    const RealType P_bot_init = 0.0)
                    : splitX{laplace_factor, grid},
                      splitY{laplace_factor, grid},
                      time_factor{time_factor, *grid},
                      grid{grid},
                      // convection_factory{convection_factory},
                      first_coord_size{grid->first_coord().mesh_size()},
                      second_coord_size{grid->second_coord().mesh_size()},
                      state{initial_state}, // init with initial condition
                      bc{bc},
                      well{well},
                      states{},
                      time_moments{},
                      P_bots{},
                      P_bot_memory{P_bot_init},
                      cur_time{initial_moment}
                {
                    time_moments.reserve(10ull);
                    states.reserve(10ull);
                    save_state();
                }

                /**
                 * @brief Сохраняет текущее состояние поля давления, момент времени и забойное давление в историю.
                 */
                void save_state()
                {
                    time_moments.push_back(cur_time);
                    states.emplace_back(state);
                    P_bots.emplace_back(P_bot_memory);
                }

                /**
                 * @brief Формирует список триплетов для построения расширенной матрицы СЛАУ.
                 * @details Включает ёмкостной и лапласов члены для узлов пласта,
                 *          а также уравнение баланса притока скважины через PI.
                 * @param A_size Полный размер СЛАУ (число узлов пласта + 1 для P_bot).
                 * @param tau Шаг по времени.
                 * @return Список триплетов для построения разреженной матрицы.
                 */
                TripletContainer set_triplets(const ptrdiff_t A_size, const RealType tau)
                {
                    TripletContainer tripletList;

                    assert(A_size == grid->mesh_size() + 1ll);
                    tripletList.reserve(8ll * A_size);
#pragma region MASS-TRANSFER-IN-RESERVOIR
#pragma region TEMPORAL-CONTRIBUTION-IN-RESERVOIR
                    // take reservoir capacity into account
                    const Eigen::ArrayXX<RealType> tau_factor{
                        time_factor.Divide(tau).eval()};
                    assert(tau_factor.rows() * tau_factor.cols() == A_size - 1ll);
                    // append capacity to the matri diagonal
                    for (auto row{0ll}; row < tau_factor.rows(); ++row)
                        for (auto col{0ll}; col < tau_factor.cols(); ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, tau_factor(row, col));
                        }
#pragma endregion
#pragma region LAPLACE-TERM-IN-RESERVOIR
                    // take Laplace contribution into account
                    assemble_y_noconvection(tripletList);
                    assemble_x_noconvection(tripletList);
#pragma endregion
#pragma endregion
#pragma region WELL-BOUNDARY-CONDITION
                    // take well condition into account
                    const auto &PI{well.PI}; // well productivity index
                    // set the P_bot coefficient
                    const auto matrix_row{A_size - 1ll}; // id of unknown bottomhole pressure
                    // set last matrix diag element
                    tripletList.emplace_back(matrix_row, matrix_row, PI.sum());
                    // set P_i,3 coeffs if non-zero
                    for (auto row{0}; row < PI.rows(); ++row)
                    { // loop over every row of the sandface
                        if (PI(row) != 0.0)
                        {
                            // set last matrix row
                            const auto matrix_col{grid->to_linear(row, 0ll)};
                            tripletList.emplace_back(A_size - 1ll, matrix_col, -PI(row));
                            // set last matrix col
                            tripletList.emplace_back(matrix_col, A_size - 1ll, -PI(row));
                        }
                    }
#pragma endregion
                    return tripletList;
                }

                /**
                 * @brief Выполняет один шаг интегрирования по времени с управлением по расходу скважины.
                 * @details Собирает расширенную матрицу СЛАУ (пласт + уравнение для P_bot),
                 *          применяет граничные условия и решает систему SparseLU.
                 *          Обновляет поле давления в пласте и значение забойного давления P_bot.
                 * @param tau Шаг интегрирования по времени.
                 */
                void advance(const RealType tau)
                {
                    ptrdiff_t A_size{first_coord_size * second_coord_size + 1ll};
                    A = Eigen::SparseMatrix<RealType>{// ctor for matrix, reservoir + bottomwell pressure
                                                      A_size,
                                                      A_size};
                    A.reserve(A_size * 6ll);

                    TripletContainer tripletList{set_triplets(A_size, tau)};
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v.value()) && !std::isinf(v.value());
                        }));
                    A.setFromTriplets(tripletList.begin(), tripletList.end());

                    const Eigen::ArrayXX<RealType> tau_factor{
                        time_factor.Divide(tau).eval()};
                    rhs = RHS_t{assemble_RHS_noconvection(state, tau_factor, A_size)};

                    assert(std::all_of(
                        rhs.cbegin(),
                        rhs.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    // BC
                    // update types of boundary conditions
                    bc.set_bc_type(cur_time + tau);
                    applyBC(A, rhs);

                    // 1D array
                    const Eigen::VectorX<RealType> solution{
                        solve_linear_problem(A, rhs).array()};

                    for (auto it{solution.cbegin()}; it != solution.cend(); ++it)
                    {
                        assert(!std::isnan(*it) && !std::isinf(*it));
                    }

                    const auto temp{solution.topRows(A_size - 1ll).
                        reshaped(first_coord_size, second_coord_size)};

                    state.cur_state = solution.topRows(A_size - 1ll).
                        reshaped(first_coord_size, second_coord_size);
                    P_bot_memory = solution.bottomRows(1ll)(0ll);

                    cur_time += tau;
                }

                /** @brief Разреженная матрица СЛАУ размера (nz*nr+1) x (nz*nr+1). */
                Eigen::SparseMatrix<RealType> A;
                /** @brief Вектор правой части СЛАУ. */
                RHS_t rhs;

                /**
                 * @brief Собирает правую часть СЛАУ без конвективного вклада.
                 * @details Первые A_size-1 элементов — ёмкостной вклад пласта.
                 *          Последний элемент — правая часть уравнения баланса расхода скважины.
                 * @param state Текущее состояние поля давления.
                 * @param tau_factor Поле ёмкостного коэффициента, делённого на tau.
                 * @param A_size Полный размер СЛАУ (пласт + 1 для P_bot).
                 * @return Вектор правой части размера A_size.
                 */
                RHS_t assemble_RHS_noconvection(
                    const auto state,
                    const auto tau_factor,
                    const auto A_size) const
                {
                    RHS_t rhs{RHS_t::Zero(A_size)};
                    rhs.topRows(A_size - 1ll) = (state.cur_state.array() * tau_factor)
                                                    .reshaped(A_size - 1ll, 1ll)
                                                    .matrix();

                    const RealType weight{Gravity::value() * well.fluid.density};
                    const auto dz{(grid->first_coord().mesh_nodes - well.history->z_ref).eval()};
                    rhs.bottomRows(1ll)(0ll) = well.history->rate() -
                                               (weight * well.PI * dz).sum();
                    return rhs;
                }

                /**
                 * @brief Результат численного интегрирования: история временных моментов, состояний и забойных давлений.
                 */
                struct Solution
                {
                    /**
                     * @brief Конструктор результата.
                     * @param times Ссылка на вектор сохранённых временных моментов.
                     * @param states Ссылка на вектор сохранённых состояний поля давления.
                     * @param P_bot Ссылка на вектор сохранённых значений забойного давления.
                     */
                    Solution(
                        const std::vector<RealType> &times,
                        const std::vector<State::State2D> &states,
                        const std::vector<RealType> &P_bot)
                        : times{times}, states{states}, P_bot{P_bot}
                    {
                    }

                    /**
                     * @brief Возвращает последний сохранённый момент времени и состояние поля давления.
                     * @return Пара (время, State2D) последнего сохранённого шага.
                     */
                    auto back() const
                    {
                        return std::pair{times.back(), states.back()};
                    }

                    /** @brief Ссылка на вектор сохранённых временных моментов. */
                    const std::vector<RealType> &times;
                    /** @brief Ссылка на вектор сохранённых значений забойного давления. */
                    const std::vector<RealType> &P_bot;
                    /** @brief Ссылка на вектор сохранённых состояний поля давления в пласте. */
                    const std::vector<State::State2D> &states;
                };

                /**
                 * @brief Возвращает объект Solution с историей всех сохранённых состояний и забойных давлений.
                 * @return Solution, ссылающийся на внутренние векторы.
                 */
                Solution solution() const
                {
                    return {time_moments, states, P_bot};
                }

                /**
                 * @brief Возвращает текущее состояние поля давления в пласте.
                 * @return Константная ссылка на State2D.
                 */
                const State::State2D &get_state() const
                {
                    return state;
                }

                /**
                 * @brief Возвращает текущее значение забойного давления.
                 * @return Текущее забойное давление P_bot.
                 */
                const RealType P_bot() const
                {
                    return P_bot_memory;
                }

            protected:
                /**
                 * @brief Добавляет вклад лапласова члена вдоль второй координаты
                 *        (без конвективного члена) для каждой строки первой координаты.
                 * @param tripletList Список триплетов для построения разреженной матрицы.
                 */
                void assemble_x_noconvection(auto &tripletList)
                {
                    //  Take every line for a fixed x node.
                    //  It is a row of 2D grid representation
                    for (auto row{0ll}; row < first_coord_size; ++row)
                    {
                        // copy Laplace term in y-direction for a fixed x
                        const SpMatrix &A{splitX.LaplaceTerm(row)};

                        // upper diagonal
                        for (auto col{0ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l + first_coord_size,
                                                     A.coeff(col, col + 1ll));
                        }

                        // main diagonal
                        const auto diag{(A.diagonal()).eval()};
                        assert(diag.size() == second_coord_size);

                        for (auto col{0ll}; col < second_coord_size; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, diag(col));
                        }

                        // lower diagonal
                        for (auto col{1ll}; col < second_coord_size; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            assert(l >= first_coord_size);
                            tripletList.emplace_back(
                                l, l - first_coord_size,
                                A.coeff(col, col - 1ll));
                        }
                    }
                }

                /**
                 * @brief Добавляет вклад лапласова члена вдоль первой координаты
                 *        (без конвективного члена) для каждого столбца второй координаты.
                 * @param tripletList Список триплетов для построения разреженной матрицы.
                 */
                void assemble_y_noconvection(auto &tripletList)
                {
                    // take every line for a fixed y-node.
                    // It is a col of 2D grid representation
                    for (auto col{0ll}; col < second_coord_size; ++col)
                    {
                        // Laplace term
                        const SpMatrix &A{splitY.LaplaceTerm(col)};

                        // upper diagonal
                        for (auto row{0ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l + 1ll,
                                                     A.coeff(row, row + 1ll));
                        }

                        // main diagonal
                        const auto diag{(A.diagonal()).eval()};
                        assert(diag.size() == first_coord_size);
                        for (auto row{0ll}; row < first_coord_size; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, diag(row));
                        }

                        // lower diagonal
                        for (auto row{1ll}; row < first_coord_size; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            assert(l >= 1ll);
                            tripletList.emplace_back(
                                l, l - 1ll,
                                A.coeff(row, row - 1ll));
                        }
                    }
                }

                /** @brief Вспомогательный объект для сборки лапласова члена вдоль второй координаты. */
                const SplittingMethod::SplitX splitX;
                /** @brief Вспомогательный объект для сборки лапласова члена вдоль первой координаты. */
                const SplittingMethod::SplitY splitY;
                /** @brief Объект граничных условий. */
                BC_t bc;
                /** @brief Константная ссылка на объект скважины (PI, fluid, history). */
                const Well_t &well;
                /** @brief Ёмкостной член, умноженный на объёмы контрольных объёмов. */
                const TemporalTerm time_factor;
                /** @brief Текущий момент времени интегрирования. */
                double cur_time;
                /** @brief Указатель на расчётную сетку (удерживает объект в памяти). */
                const cptr<Grid2D_t> grid;
                /** @brief Число узлов по первой (вертикальной) координате сетки. */
                const std::ptrdiff_t first_coord_size;
                /** @brief Число узлов по второй (радиальной) координате сетки. */
                const std::ptrdiff_t second_coord_size;
                /** @brief Текущее состояние поля давления в пласте. */
                State::State2D state;
                /** @brief Текущее значение забойного давления скважины. */
                RealType P_bot_memory;
                /** @brief История сохранённых состояний поля давления. */
                std::vector<State::State2D> states;
                /** @brief Временные моменты и соответствующие значения забойного давления. */
                std::vector<RealType> time_moments, P_bots;

            protected:
                /** @brief Объект SparseLU для решения линейной СЛАУ. */
                Eigen::SparseLU<SpMatrix> lu;

                /**
                 * @brief Решает линейную СЛАУ Ax = b методом SparseLU.
                 * @param A Разреженная матрица системы.
                 * @param b Вектор правой части.
                 * @return Вектор решения x.
                 * @throws std::runtime_error если LU-разложение завершилось ошибкой.
                 */
                Eigen::VectorXd solve_linear_problem(
                    const SpMatrix &A,
                    const Eigen::VectorX<RealType> &b)
                {
                    // A.makeCompressed();
                    Eigen::SparseLU<SpMatrix> lu;
                    lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                    lu.factorize(A);
                    if (lu.info() != Eigen::Success)
                    {
                        throw std::runtime_error("LU decomposition failed!");
                    }
                    return lu.solve(b);
                }

                /// @brief Apply boundary conditions of the problem
                /// @param A NxN sparse matrix of the problem with a row per every node of the 2D mesh
                /// @param b Nx1 vector of the rhs of the algebraic problem
                void applyBC(SpMatrix &A, Eigen::VectorX<RealType> &b)
                {
                    { // west face
                        const auto col{0ll};
                        {
                            auto row{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                    }
                    { // east face
                        const auto col{second_coord_size - 1ll};
                        {
                            auto row{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l - first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l - first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l - first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                    }

                    { // south face
                        const auto row{0ll};
                        {
                            const auto col{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l - first_coord_size, l + 1}};

                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                    }
                    { // north face
                        const auto row{first_coord_size - 1ll};
                        {
                            const auto col{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l - 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                    }
                }
            };
        } // FullImplicit
    } // EqSolver
} // GPN