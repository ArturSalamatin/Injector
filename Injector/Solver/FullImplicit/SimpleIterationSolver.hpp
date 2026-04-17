/**
 * @file SimpleIterationSolver.hpp
 * @brief Нелинейный решатель методом простых итераций для задачи фильтрации в пористой среде.
 * @details Содержит NonlinearTemporalTerm, NonlinearLaplaceTerm и SimpleIterationSolver —
 *          полностью неявный итерационный решатель СЛАУ с нелинейными коэффициентами
 *          (нелинейная ёмкость и проницаемость), зависящими от давления.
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
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    namespace EqSolver
    {
        /**
         * @brief Нелинейный ёмкостной член временной производной.
         * @details Хранит ёмкостной коэффициент как функцию давления (нелинейный случай).
         *          На каждой итерации вычисляет значение ёмкости и её производную по давлению
         *          при текущем приближении и делит на шаг по времени.
         * @tparam Capacity_t Тип нелинейного ёмкостного коэффициента с методами
         *         operator()(P), D_DP(P) и init_capacity().
         */
        template <typename Capacity_t>
        struct NonlinearTemporalTerm
        {
            /** @brief Тип двумерного поля значений. */
            using Field_t = Eigen::ArrayXX<RealType>;

            /**
             * @brief Конструктор: принимает нелинейный ёмкостной коэффициент по rvalue-ссылке.
             * @tparam Capacity_t Тип нелинейного ёмкостного коэффициента.
             * @param factor Нелинейный ёмкостной коэффициент (перемещается во внутреннее хранилище).
             */
            template <typename Capacity_t>
            NonlinearTemporalTerm(
                Capacity_t &&factor)
                : factor{std::move(factor)}
            {
                // factor is move-constructed,
                // so, keep this assignment in ctor body
                const_cast<Field_t &>(init_capacity) =
                    factor.init_capacity();
            }

            /**
             * @brief Делит заданное поле на шаг по времени dt.
             * @param dt Шаг по времени (должен быть > 0).
             * @param field Поле, которое нужно разделить на dt.
             * @return Поле, делённое на dt.
             */
            auto Divide(const RealType dt, const auto &field) const
            {
                assert(dt > 0.0);
                return (static_cast<RealType>(1.0) / dt) * field;
            }

            /**
             * @brief Вычисляет и сохраняет начальное приближение ёмкости, делённое на dt.
             * @details Вызывается в начале каждого временного шага до итерационного цикла.
             * @param dt Шаг по времени.
             */
            void start_divide_by_time_step(const RealType dt)
            {
                const_cast<Field_t &>(init_guess_by_dt) = Divide(dt, init_capacity);
            }
            /**
             * @brief Вычисляет ёмкость и её производную по давлению при текущем приближении, делённые на dt.
             * @details Вызывается на каждой итерации метода простых итераций.
             * @param dt Шаг по времени.
             * @param guess_P Текущее приближение поля давления.
             */
            void iterative_divide_by_time_step(const RealType dt, const Field_t &guess_P)
            {
                const_cast<Field_t &>(cur_guess_by_dt) = Divide(dt, factor(guess_P));
                const_cast<Field_t &>(cur_D_guess_DP_by_dt) = Divide(dt, factor.D_DP(guess_P));
            }

            /** @brief Нелинейный ёмкостной коэффициент как функция давления. */
            const Capacity_t factor;
            /** @brief Начальная ёмкость (при t^n), вычисленная в начале временного шага. */
            const Field_t init_capacity;
            /** @brief Начальная ёмкость, делённая на dt (для правой части СЛАУ). */
            const Field_t init_guess_by_dt;
            /** @brief Текущее значение ёмкости при текущем приближении давления, делённое на dt. */
            const Field_t cur_guess_by_dt;
            /** @brief Производная ёмкости по давлению при текущем приближении, делённая на dt (для якобиана). */
            const Field_t cur_D_guess_DP_by_dt;
        };

        /**
         * @brief Нелинейный лапласов член (коэффициент проницаемости как функция давления).
         * @details Хранит нелинейный коэффициент проницаемости и его производную по давлению
         *          при текущем приближении. Обновляется на каждой итерации.
         * @tparam Laplace_t Тип нелинейного коэффициента с методами operator()(P) и D_DP(P).
         */
        template <typename Laplace_t>
        struct NonlinearLaplaceTerm
        {
            /** @brief Тип двумерного поля значений. */
            using Field_t = Eigen::ArrayXX<RealType>;

            /**
             * @brief Конструктор: принимает нелинейный коэффициент проницаемости по rvalue-ссылке.
             * @tparam Laplace_t Тип нелинейного коэффициента проницаемости.
             * @param factor Нелинейный коэффициент проницаемости (перемещается во внутреннее хранилище).
             */
            template <typename Laplace_t>
            NonlinearLaplaceTerm(
                Laplace_t &&factor)
                : factor{std::move(factor)}
            {
            }

            /**
             * @brief Вычисляет значение коэффициента проницаемости и его производную по давлению
             *        при текущем приближении поля давления.
             * @param guess_P Текущее приближение двумерного поля давления.
             */
            void set_cur_guess(const Field_t &guess_P)
            {
                const_cast<Field_t &>(cur_guess) = factor(guess_P);
                const_cast<Field_t &>(cur_D_guess_DP) = factor.D_DP(guess_P);
            }

            /** @brief Нелинейный коэффициент проницаемости как функция давления. */
            const Laplace_t factor;
            /** @brief Текущее значение коэффициента проницаемости при текущем приближении давления. */
            const Field_t cur_guess;
            /** @brief Производная коэффициента проницаемости по давлению при текущем приближении (для якобиана). */
            const Field_t cur_D_guess_DP;
        };
    } // EqSolver
} // GPN

namespace GPN
{
    namespace EqSolver
    {
        namespace IterativeSolvers
        {
            /**
             * @brief Нелинейный итерационный решатель задачи фильтрации методом простых итераций.
             * @details Реализует полностью неявную схему для нелинейного уравнения фильтрации
             *          с нелинейными ёмкостным и лапласовым членами. На каждом шаге по времени
             *          итерирует до сходимости, обновляя коэффициенты матрицы при каждой итерации.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @tparam Capacity_t Тип нелинейного ёмкостного коэффициента.
             * @tparam Laplace_t Тип нелинейного коэффициента проницаемости.
             * @tparam BC_t Тип граничных условий с возможными дополнительными неизвестными.
             */
            template <
                typename Grid2D_t,
                typename Capacity_t,
                typename Laplace_t,
                typename BC_t>
            struct SimpleIterationSolver : public GPN::EqSolver::BaseNonlinearSolver
            {
                /** @brief Псевдоним базового класса. */
                using Base = GPN::EqSolver::BaseNonlinearSolver;

                using Base::A;
                using Base::rhs;

                /**
                 * @brief Конструктор нелинейного итерационного решателя.
                 * @param time_factor Нелинейный ёмкостной коэффициент (перемещается).
                 * @param laplace_factor Нелинейный коэффициент проницаемости (перемещается).
                 * @param grid Указатель на двумерную расчётную сетку.
                 * @param initial_state Начальное поле давления вне поверхности скважины (r_w <= r <= R_ext).
                 * @param bc_factory Фабрика граничных условий.
                 * @param current_moment Момент времени в начале текущего шага интегрирования.
                 */
                SimpleIterationSolver(
                    Capacity_t &&time_factor,
                    Laplace_t &&laplace_factor,
                    const cptr<Grid2D_t> grid,
                    const auto &initial_state,
                    const auto &bc_factory,
                    const RealType current_moment)
                    : Base{
                          initial_state,
                          grid->mesh_size() + BC_t::added_unknowns(),
                          grid->first_coord().mesh_size(),
                          grid->second_coord().mesh_size(),
                          current_moment},
                      time_factor{std::move(time_factor)},
                      laplace_factor{std::move(laplace_factor)},
                      grid{grid},
                      bc{[&]()
                         {
                             if constexpr (BC_t::added_unknowns() > 0ll)
                             {
                                 auto bc_obj = bc_factory.boundary_condition_factory(
                                     Base::guess,
                                     Eigen::Map<Eigen::VectorX<RealType>>(
                                         this->overall_guess.data() + Base::field_size,
                                         BC_t::added_unknowns()));
                                 this->overall_guess.tail(BC_t::added_unknowns()) =
                                     bc_factory.initial_added_unknowns();
                                 return bc_obj;
                             }
                             else
                                 return bc_factory.boundary_condition_factory(Base::guess);
                         }()}
                {
                    assert(Base::A_size == grid->mesh_size() + BC_t::added_unknowns());
                }

                /**
                 * @brief Выполняет одну итерацию метода простых итераций: сборка матрицы, правой части,
                 *        применение граничных условий и решение линейной СЛАУ.
                 * @return Вектор поправки к текущему приближению поля давления.
                 */
                auto iterate_once()
                {
                    // set permeability*rho/mu value and its derivative
                    // for the current guess.
                    laplace_factor.set_cur_guess(Base::guess);

                    assemble_matrix();
                    assemble_RHS();
                    Base::applyBC(bc, grid);

                    return Base::solve_linear_problem();
                }

                /**
                 * @brief Выполняет один шаг интегрирования по времени методом простых итераций.
                 * @details Итерирует до достижения относительной погрешности менее 1e-9 или абсолютной менее 1e-11.
                 *          Максимальное число итераций — 50.
                 * @param tau Шаг интегрирования по времени (должен быть > 0).
                 */
                void advance(const RealType tau)
                {
                    assert(tau > 0.0);
                    // set capacity value and its derivative
                    // for the current guess.
                    // divide capacity factors by dt
                    time_factor.start_divide_by_time_step(tau);

                    // iterate within a time step
                    bool is_converged{false};
                    const auto s_max{50ll};
                    ptrdiff_t s{0ll};
                    auto max_delta{0.0};
                    auto max_guess{0.0};
                    while ((is_converged == false) && (s < s_max))
                    {
                        // update nonlinear boundary conditions
                        bc.set_bc_type(cur_time, tau);
                        // 2D view
                        // set capacity value and its derivative
                        // for the current guess.
                        // divide capacity factors by dt
                        time_factor.iterative_divide_by_time_step(tau, Base::guess);
                        const auto delta{iterate_once()};
                        // accumulate guess by adding the delta
                        Base::overall_guess += delta;
                        // is converged?
                        max_delta = delta/*.head(Base::field_size)*/.array().abs().maxCoeff();
                        const GridNodeValues2D temp{Base::guess.colwise() - Base::guess.rightCols(1ll).col(0ll)};
                        // take diffs from external contour pressure as ref values
                        max_guess = (Base::guess.colwise() - Base::guess.rightCols(1ll).col(0ll)).abs().maxCoeff();
                        is_converged = (max_delta < 1e-9 * max_guess) || (max_delta < 1e-11);

                        ++s;
                    }

                    // save the last guess
                    state.cur_state = guess;
                    cur_time += tau;
                }

                /**
                 * @brief Собирает разреженную матрицу СЛАУ с учётом нелинейных коэффициентов.
                 * @details Использует текущие значения ёмкости и проницаемости (и их производных по давлению)
                 *          для формирования диагональных и внедиагональных элементов матрицы.
                 *          Непроницаемые слои (is_permeable == 0) заменяются единичными строками.
                 */
                void assemble_matrix()
                {
                    const auto &is_permeable{time_factor.factor.is_permeable()};
                    // total nmbr of cells outside the sandface
                    assert(A_size == grid->mesh_size() + BC_t::added_unknowns());

                    // vector for the sparse matrix coefficients
                    TripletContainer tripletList;
                    tripletList.reserve(6ll * A_size);

                    // tau_factor = DcapacityDp/tau multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    const auto &tau_factor{time_factor.cur_D_guess_DP_by_dt};
                    const auto &K{laplace_factor.cur_guess};
                    const auto &DKDP{laplace_factor.cur_D_guess_DP};
                    assert(A_size - BC_t::added_unknowns() == tau_factor.size());
                    assert(A_size - BC_t::added_unknowns() - first_coord_size == K.size());

                    const auto sz{second_coord_size - 1ll};
                    const auto temp{(((Base::guess.rightCols(sz) - Base::guess.leftCols(sz)) * DKDP) / 2.0).eval()};

                    auto main_diag_coeffs{tau_factor};
                    main_diag_coeffs.rightCols(sz) += K + temp;
                    main_diag_coeffs.leftCols(sz) += K - temp;

                    // put the capacity term into the tripletList
                    for (auto row{0ll}; row < tau_factor.rows(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
                            { // leftmost col
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (Base::guess(row, col) - Base::guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                            }
                            { // internal cols
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (Base::guess(row, col) - Base::guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                                    tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (Base::guess(row, col) - Base::guess(row, col - 1ll)) * DKDP(row, col - 1ll) / 2.0);
                                }
                            }
                            { // rightmost col
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (Base::guess(row, col) - Base::guess(row, col - 1ll)) * DKDP(row, col - 1ll) / 2.0);
                            }
                        }
                        else
                        {
                            for (auto col{0ll}; col < tau_factor.cols(); ++col)
                            {
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, 1.0);
                            }
                        }
                    }

                    if constexpr (BC_t::added_unknowns() > 0ll)
                    {
                        bc.set_triplet(tripletList);
                    }
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v.value()) && !std::isinf(v.value());
                        }));
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [this](const auto &v)
                        {
                            return (v.row() < this->A_size) && (v.row() >= 0ll);
                        }));
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [this](const auto &v)
                        {
                            return (v.col() < this->A_size) && (v.col() >= 0ll);
                        }));

                    // assume that the total nmbr of unknows
                    // is just a scalar value per mesh cell.
                    // TODO: add unknows for the well BCs
                    A = Eigen::SparseMatrix<RealType>{
                        // ctor for matrix
                        A_size,
                        A_size};
                    // nmbr of nonzeros in A is less than 5 diagonals
                    // for pure diffusional equation
                    A.reserve(A_size * 5ll);

                    A.setFromTriplets(tripletList.begin(), tripletList.end());
                }

                /**
                 * @brief Собирает вектор правой части СЛАУ.
                 * @details Вычисляет вклад ёмкостного члена (разность ёмкости на текущей и начальной итерации)
                 *          и лапласова члена (потоки между контрольными объёмами) при текущем приближении давления.
                 */
                void assemble_RHS()
                {
                    rhs.fill(0.0);
                    rhs_field = -(time_factor.cur_guess_by_dt - time_factor.init_guess_by_dt);

                    const auto &K{laplace_factor.cur_guess};

                    const auto sz{second_coord_size - 1ll};
                    // view as a single column
                    const GridNodeValues2D temp{
                        (Base::guess.leftCols(sz).array() * K.array() -
                         Base::guess.rightCols(sz).array() * K.array())};

                    rhs_field.leftCols(sz) -= temp;
                    rhs_field.rightCols(sz) -= -temp;

                    assert(std::all_of(
                        rhs.cbegin(),
                        rhs.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    const auto &is_permeable{time_factor.factor.is_permeable()};
                    for (auto row{0ll}; row < is_permeable.rows(); ++row)
                    {
                        if (is_permeable(row) == 0.0)
                        {
                            for (auto col{0ll}; col < second_coord_size; ++col)
                            {
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                rhs(l) = 0.0;
                            }
                        }
                    }

                    if constexpr (BC_t::added_unknowns() > 0ll)
                    {
                        bc.set_rhs(
                            Eigen::Map<Eigen::VectorX<RealType>>(
                                // pointer to the first variable added because of 
                                // boundary conditions
                                rhs.data()+field_size, 
                                // nmbr of new variables because of boundary conditions
                                BC_t::added_unknowns()));
                    }
                }

                /**
                 * @brief Результат численного интегрирования: массив временных моментов и соответствующих состояний.
                 */
                struct Solution
                {
                    /**
                     * @brief Конструктор результата.
                     * @param times Ссылка на вектор сохранённых временных моментов.
                     * @param states Ссылка на вектор сохранённых состояний поля давления.
                     */
                    Solution(
                        const std::vector<RealType> &times,
                        const std::vector<State::State2D> &states)
                        : times{times}, states{states}
                    {
                    }

                    /**
                     * @brief Возвращает последний сохранённый момент времени и соответствующее состояние.
                     * @return Пара (время, State2D) последнего сохранённого шага.
                     */
                    auto back() const
                    {
                        return std::pair{times.back(), states.back()};
                    }

                    /** @brief Ссылка на вектор сохранённых временных моментов. */
                    const std::vector<RealType> &times;
                    /** @brief Ссылка на вектор сохранённых состояний поля давления. */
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

            protected:
                /** @brief Объект граничных условий, возможно содержащий дополнительные неизвестные. */
                BC_t bc;
                /** @brief Нелинейный ёмкостной член, обновляемый на каждой итерации. */
                NonlinearTemporalTerm<Capacity_t> time_factor;
                /** @brief Нелинейный лапласов член (проницаемость), обновляемый на каждой итерации. */
                NonlinearLaplaceTerm<Laplace_t> laplace_factor;
                /** @brief Указатель на расчётную сетку (удерживает объект в памяти). */
                const cptr<Grid2D_t> grid;
            };
        } // SplittingMethod
    } // EqSolver
} // GPN