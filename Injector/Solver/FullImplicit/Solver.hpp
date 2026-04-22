/**
 * @file Solver.hpp
 * @brief Полностью неявный решатель задачи теплопереноса (или фильтрации) на 2D сетке.
 * @details Реализует полностью неявную схему методом конечных объёмов для уравнения
 *          с ёмкостным, лапласовым и (опционально) конвективным членами.
 *          Граничные условия применяются через GeneralBC.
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

namespace GPN
{
    namespace EqSolver
    {
        namespace FullImplicit
        {
            /**
             * @brief Полностью неявный решатель для 2D задачи теплопереноса или фильтрации.
             * @details На каждом шаге по времени собирает разреженную матрицу СЛАУ,
             *          включающую ёмкостной, лапласов и (опционально) конвективный члены,
             *          применяет граничные условия и решает систему методом SparseLU.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @tparam Capacity_t Тип ёмкостного коэффициента с методом values().
             * @tparam ConvectionTermFactory_t Тип фабрики конвективного поля или EmptyConvectionField.
             * @tparam BC_t Тип объекта граничных условий.
             */
            template <
                typename Grid2D_t,
                typename Capacity_t,
                typename ConvectionTermFactory_t,
                typename BC_t>
            struct Solver
            {
                /** @brief Тип неизменяемого вектора правой части. */
                using cRHS_t = const Eigen::VectorX<RealType>;
                /** @brief Тип вектора правой части СЛАУ. */
                using RHS_t = Eigen::VectorX<RealType>;

                /**
                 * @brief Конструктор полностью неявного решателя.
                 * @tparam LaplaceFactor_t Тип лапласова коэффициента (теплопроводность, проницаемость).
                 * @param laplace_factor Лапласов коэффициент на гранях контрольных объёмов.
                 * @param grid Указатель на двумерную расчётную сетку.
                 * @param time_factor Ёмкостной коэффициент уравнения.
                 * @param convection_factory Указатель на фабрику конвективного поля (или EmptyConvectionField).
                 * @param initial_state Начальное состояние поля (температура или давление).
                 * @param bc Объект граничных условий.
                 * @param initial_moment Начальный момент времени.
                 */
                template <
                    typename LaplaceFactor_t>
                Solver(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid2D_t> grid,
                    const Capacity_t &time_factor,
                    ptr<ConvectionTermFactory_t> convection_factory,
                    const State::State2D &initial_state,
                    const BC_t &bc,
                    const RealType initial_moment)
                    : splitX{laplace_factor, grid},
                      splitY{laplace_factor, grid},
                      time_factor{time_factor, *grid},
                      grid{grid},
                      convection_factory{convection_factory},
                      first_coord_size{grid->first_coord().mesh_size()},
                      second_coord_size{grid->second_coord().mesh_size()},
                      state{initial_state}, // init with initial condition
                      bc{bc},
                      states(),
                      time_moments(),
                      cur_time{initial_moment}
                {
                    time_moments.reserve(10ull);
                    states.reserve(10ull);
                    save_state();
                }
                //        Solver(const Solver &) = default;
                //        Solver(Solver &&) noexcept = default;

                /**
                 * @brief Сохраняет текущее состояние поля и момент времени в историю.
                 */
                void save_state()
                {
                    time_moments.push_back(cur_time);
                    states.emplace_back(state);
                }

                /**
                 * @brief Выполняет один шаг интегрирования по времени полностью неявной схемой.
                 * @details Собирает матрицу СЛАУ (лапласов член + ёмкостной член на диагонали),
                 *          правую часть, применяет граничные условия и решает систему SparseLU.
                 *          Конвективный член добавляется только при наличии конвективного поля.
                 * @param tau Шаг интегрирования по времени.
                 */
                void advance(const RealType tau)
                {
                    if constexpr (std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField> == false)
                    { // there is convection field
                        // update convection field
                        convection_factory->set_flow_field(cur_time, tau);
                    }

                    ptrdiff_t A_size{first_coord_size * second_coord_size};
                    assert(A_size == grid->mesh_size());
                    A = Eigen::SparseMatrix<RealType>{// ctor for matrix
                                                    A_size,
                                                    A_size};

                    A.reserve(A_size * 5ll);

                    TripletContainer tripletList;
                    tripletList.reserve(6ll * A_size);

                    // tau_factor = capacity/tau multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    const Eigen::ArrayXX<RealType> tau_factor{
                        time_factor.Divide(tau).eval()};

                    assert(A_size == tau_factor.size());

                    if constexpr (std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField> == false)
                    { // there is convection field
                        assemble_y(tripletList);
                        assemble_x(tripletList);
                    }
                    else
                    { // there is no convection field
                        assemble_y_noconvection(tripletList);
                        assemble_x_noconvection(tripletList);
                    }

                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v.value()) && !std::isinf(v.value());
                        }));

                    A.setFromTriplets(tripletList.begin(), tripletList.end());
                    A.diagonal() = A.diagonal() + tau_factor.reshaped(A_size, 1ll).matrix();

                    rhs = RHS_t{};
                    if constexpr (std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField> == false)
                    { // there is convection field
                        rhs = assemble_RHS(state, tau_factor, A_size, tau);
                    }
                    else
                    { // there is no convection field
                        rhs = assemble_RHS_noconvection(state, tau_factor, A_size);
                    }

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
                    

                    assert(std::all_of(
                        rhs.cbegin(),
                        rhs.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    state.cur_state = solve_linear_problem(A, rhs).array().reshaped(first_coord_size, second_coord_size);

                    for (auto col{0ll}; col < state.cur_state.cols(); ++col)
                        for (auto row{0ll}; row < state.cur_state.rows(); ++row)
                        {
                            assert(!std::isnan(state.cur_state(row, col)) && !std::isinf(state.cur_state(row, col)));
                        }

                    cur_time += tau;
                }

                /** @brief Разреженная матрица СЛАУ размера (nz*nr) x (nz*nr). */
                Eigen::SparseMatrix<RealType> A;
                /** @brief Вектор правой части СЛАУ. */
                RHS_t rhs;

                /**
                 * @brief Собирает правую часть СЛАУ с учётом конвективного вклада эффекта Джоуля–Томсона.
                 * @param state Текущее состояние поля (температура предыдущего шага).
                 * @param tau_factor Поле ёмкостного коэффициента, делённого на tau.
                 * @param A_size Размер СЛАУ (число неизвестных).
                 * @param tau Шаг по времени.
                 * @return Вектор правой части с вкладами ёмкостного и JT-членов.
                 */
                RHS_t assemble_RHS(
                    const auto state,
                    const auto tau_factor,
                    const auto A_size,
                    const auto tau) const
                {
                    return (state.cur_state.array() * tau_factor +
                            convection_factory->get_spatial_JT_contribution() +
                            convection_factory->get_temporal_JT_contribution() / tau)
                        .reshaped(A_size, 1ll)
                        .matrix();
                }

                /**
                 * @brief Собирает правую часть СЛАУ без конвективного вклада.
                 * @param state Текущее состояние поля (температура предыдущего шага).
                 * @param tau_factor Поле ёмкостного коэффициента, делённого на tau.
                 * @param A_size Размер СЛАУ (число неизвестных).
                 * @return Вектор правой части с вкладом только ёмкостного члена.
                 */
                RHS_t assemble_RHS_noconvection(
                    const auto state,
                    const auto tau_factor,
                    const auto A_size) const
                {
                    return (state.cur_state.array() * tau_factor)
                        .reshaped(A_size, 1ll)
                        .matrix();
                }

                /**
                 * @brief Результат численного интегрирования: история временных моментов и состояний поля.
                 */
                struct Solution
                {
                    /**
                     * @brief Конструктор результата.
                     * @param times Ссылка на вектор сохранённых временных моментов.
                     * @param states Ссылка на вектор сохранённых состояний поля.
                     */
                    Solution(
                        const std::vector<RealType> &times,
                        const std::vector<State::State2D> &states)
                        : times{times}, states{states}
                    {
                    }

                    /**
                     * @brief Возвращает последний сохранённый момент времени и состояние поля.
                     * @return Пара (время, State2D) последнего сохранённого шага.
                     */
                    auto back() const
                    {
                        return std::pair{times.back(), states.back()};
                    }

                    /** @brief Ссылка на вектор сохранённых временных моментов. */
                    const std::vector<RealType> &times;
                    /** @brief Ссылка на вектор сохранённых состояний поля. */
                    const std::vector<State::State2D> &states;
                };

                /**
                 * @brief Возвращает объект Solution с историей всех сохранённых состояний.
                 * @return Solution, ссылающийся на внутренние векторы time_moments и states.
                 */
                Solution solution() const
                {
                    return {time_moments, states};
                }

                /**
                 * @brief Возвращает текущее состояние поля неизвестных.
                 * @return Константная ссылка на State2D.
                 */
                const State::State2D &get_state() const
                {
                    return state;
                }

            protected:
                /**
                 * @brief Добавляет в список триплетов вклад лапласова члена вдоль второй координаты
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
                 * @brief Добавляет вклад лапласова и конвективного членов вдоль второй координаты
                 *        (схема «upwind») для каждой строки первой координаты.
                 * @param tripletList Список триплетов для построения разреженной матрицы.
                 */
                void assemble_x(auto &tripletList)
                {
                    const auto &split_flow_field_pos{
                        convection_factory->get_heat_flow_in_axes2_pos()};
                    const auto &split_flow_field_neg{
                        convection_factory->get_heat_flow_in_axes2_neg()};

                    const auto &pressure{convection_factory->get_pressure_field()};

                    //  Take every line for a fixed x node.
                    //  It is a row of 2D grid representation
                    for (auto row{0ll}; row < first_coord_size; ++row)
                    {
                        // copy Laplace term in y-direction for a fixed x
                        const SpMatrix &A{splitX.LaplaceTerm(row)};
                        const auto &flow_plus{split_flow_field_pos.row(row)};
                        const auto &flow_minus{split_flow_field_neg.row(row)};

                        // upper diagonal
                        for (auto col{0ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l + first_coord_size,
                                                     A.coeff(col, col + 1ll) + flow_minus(col + 1ll));
                        }

                        // main diagonal
                        const auto diag{(
                                            A.diagonal() +
                                            (flow_plus.matrix().head(second_coord_size) -
                                             flow_minus.matrix().tail(second_coord_size))
                                                .transpose())
                                            .eval()};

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
                                A.coeff(col, col - 1ll) - flow_plus(col));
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

                /**
                 * @brief Добавляет вклад лапласова и конвективного членов вдоль первой координаты
                 *        (схема «upwind») для каждого столбца второй координаты.
                 * @param tripletList Список триплетов для построения разреженной матрицы.
                 */
                void assemble_y(auto &tripletList)
                {
                    const auto &split_flow_field_pos{
                        convection_factory->get_heat_flow_in_axes1_pos()};
                    const auto &split_flow_field_neg{
                        convection_factory->get_heat_flow_in_axes1_neg()};

                    // take every line for a fixed y-node.
                    // It is a col of 2D grid representation
                    for (auto col{0ll}; col < second_coord_size; ++col)
                    {
                        // Laplace term
                        const SpMatrix &A{splitY.LaplaceTerm(col)};

                        const auto &flow_plus{split_flow_field_pos.col(col)};
                        const auto &flow_minus{split_flow_field_neg.col(col)};

                        // upper diagonal
                        for (auto row{0ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(
                                l, l + 1ll,
                                A.coeff(row, row + 1ll) + flow_minus(row + 1ll));
                        }

                        // main diagonal
                        const auto diag{(
                                            A.diagonal() +
                                            flow_plus.matrix().head(first_coord_size) -
                                            flow_minus.matrix().tail(first_coord_size))
                                            .eval()};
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
                                A.coeff(row, row - 1ll) - flow_plus(row));
                        }
                    }
                }

                /** @brief Вспомогательный объект для сборки лапласова члена вдоль второй координаты (фиксированная первая). */
                const SplittingMethod::SplitX splitX;
                /** @brief Вспомогательный объект для сборки лапласова члена вдоль первой координаты (фиксированная вторая). */
                const SplittingMethod::SplitY splitY;
                /** @brief Объект граничных условий. */
                BC_t bc;
                /** @brief Ёмкостной член, умноженный на объёмы контрольных объёмов. */
                const TemporalTerm time_factor;
                /** @brief Текущий момент времени интегрирования. */
                double cur_time;
                /** @brief Указатель на фабрику конвективного поля (обновляется на каждом шаге). */
                ptr<ConvectionTermFactory_t> convection_factory;
                /** @brief Указатель на расчётную сетку (удерживает объект в памяти). */
                const cptr<Grid2D_t> grid;
                /** @brief Число узлов по первой (вертикальной) координате сетки. */
                const std::ptrdiff_t first_coord_size;
                /** @brief Число узлов по второй (радиальной) координате сетки. */
                const std::ptrdiff_t second_coord_size;
                /** @brief Текущее состояние поля неизвестных. */
                State::State2D state;
                /** @brief История сохранённых состояний поля. */
                std::vector<State::State2D> states;
                /** @brief Временные моменты, соответствующие сохранённым состояниям. */
                std::vector<RealType> time_moments;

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