/**
 * @file HeatSolver.hpp
 * @brief Неявный решатель уравнения теплопереноса. Нелинейные члены сносятся на предыдущий временной слой.
 * @details Содержит структуры для нелинейных временного, диффузионного и конвективного
 *          членов, а также шаблонный класс FullImplicitSolver, выполняющий сборку
 *          матрицы и правой части методом контрольных объёмов с полностью неявной схемой.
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
        namespace Heat
        {
            /**
             * @brief Нелинейный временной член уравнения теплопереноса.
             * @details Хранит коэффициент теплоёмкости, умноженный на объёмы
             *          контрольных объёмов. Перед каждым временным шагом вызывается
             *          start_divide_by_time_step, делящий коэффициент на dt.
             * @tparam Capacity_t Тип фабрики теплоёмкости (например, Capacity из CompressibleGasTempSolverFactory).
             */
            template <typename Capacity_t>
            struct NonlinearTemporalTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                /**
                 * @brief Конструктор.
                 * @param factor Фабрика теплоёмкости (перемещается внутрь).
                 */
                NonlinearTemporalTerm(
                    Capacity_t &&factor)
                    : factor{std::move(factor)},
                      tau{0.0}
                {
                }

                /**
                 * @brief Инициализирует коэффициент 1/dt * C(T_n, P) для начала шага.
                 * @details Вычисляет init_capacity по начальному полю T_n и делит на dt.
                 * @param dt Размер временного шага (должен быть > 0).
                 */
                void start_divide_by_time_step(const RealType dt)
                {
                    assert(dt > 0.0);
                    const_cast<RealType &>(tau) = dt;
                    // factor is move-constructed,
                    // so, keep this assignment in ctor body
                    const_cast<Field_t &>(init_capacity) =
                        this->factor.init_capacity();
                    const_cast<Field_t &>(init_guess_by_dt) = Divide(dt, init_capacity);
                }

                /**
                 * @brief Заглушка для итерационного обновления в нелинейных итерациях.
                 * @details Коэффициент заморожен на значении T_n: обновление не производится.
                 */
                void iterative_divide_by_time_step([[maybe_unused]] const Field_t /*dt*/)
                {
                }

                /** @brief Поле C(T_n, P) / dt — коэффициент при диагонали матрицы. */
                const Field_t init_guess_by_dt;

            protected:
                /** @brief Поле теплоёмкости C(T_n, P_{n+1}), вычисленное в начале шага. */
                const Field_t init_capacity;
                /** @brief Фабрика теплоёмкости, замороженная на значении T_n. */
                const Capacity_t factor;

                /**
                 * @brief Делит поле @p field на шаг времени @p dt.
                 * @param dt Шаг времени (> 0).
                 * @param field Исходное поле.
                 * @return Поле, разделённое на @p dt.
                 */
                auto Divide(const RealType dt, const auto &field) const
                {
                    assert(dt > 0.0);
                    return (static_cast<RealType>(1.0) / dt) * field;
                }

                /** @brief Текущий шаг времени, сохранённый для внутреннего использования. */
                const RealType tau;
            };

            /**
             * @brief Нелинейный диффузионный (лапласовый) член уравнения теплопереноса.
             * @details Хранит значения теплопроводности на гранях контрольных объёмов
             *          по двум направлениям, вычисленные по начальному приближению T_n.
             * @tparam Laplace_t Тип фабрики лапласового члена (например, Laplace из CompressibleGasTempSolverFactory).
             */
            template <typename Laplace_t>
            struct NonlinearLaplaceTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                /**
                 * @brief Конструктор.
                 * @param factor Фабрика лапласового члена (перемещается внутрь).
                 */
                NonlinearLaplaceTerm(
                    Laplace_t &&factor)
                    : factor{std::move(factor)}
                {
                }

                /**
                 * @brief Вычисляет коэффициенты теплопроводности на гранях по текущему приближению.
                 * @details Заполняет cur_guess_axes1 и cur_guess_axes2 в начале временного шага.
                 * @param guess_T Начальное приближение поля температуры.
                 */
                void set_start([[maybe_unused]] const Field_t &guess_T)
                {
                    const_cast<Field_t &>(cur_guess_axes1) = factor.laplace_axes1(guess_T);
                    const_cast<Field_t &>(cur_guess_axes2) = factor.laplace_axes2(guess_T);
                }

                /**
                 * @brief Заглушка итерационного обновления коэффициентов теплопроводности.
                 * @details Коэффициенты заморожены: обновление не производится.
                 */
                void set_cur_guess([[maybe_unused]] const Field_t & /*guess_T*/)
                {
                }

                /** @brief Фабрика лапласового члена. */
                const Laplace_t factor;
                /** @brief Коэффициенты теплопроводности по первой оси (нормаль вдоль оси 1). */
                const Field_t cur_guess_axes1;
                /** @brief Коэффициенты теплопроводности по второй оси (нормаль вдоль оси 2). */
                const Field_t cur_guess_axes2;
            };

            /**
             * @brief Нелинейный конвективный член уравнения теплопереноса.
             * @details Хранит положительные и отрицательные тепловые потоки (схема донорных ячеек)
             *          на гранях контрольных объёмов по двум направлениям.
             * @tparam Convection_t Тип фабрики конвективного члена.
             */
            template <typename Convection_t>
            struct NonlinearConvectionTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                /**
                 * @brief Конструктор.
                 * @param factor Фабрика конвективного члена (перемещается внутрь).
                 */
                NonlinearConvectionTerm(
                    Convection_t &&factor)
                    : factor{std::move(factor)}
                {
                }

                /**
                 * @brief Инициализирует тепловые потоки на гранях в начале временного шага.
                 * @details Заполняет cur_guess_pos/neg_axes1/2 значениями из фабрики.
                 */
                void set_start([[maybe_unused]] const auto & /*guess_T*/)
                {
                    cur_guess_pos_axes1 = factor.convection_axes1.face_heat_flux_pos();
                    cur_guess_neg_axes1 = factor.convection_axes1.face_heat_flux_neg();
                    cur_guess_pos_axes2 = factor.convection_axes2.face_heat_flux_pos();
                    cur_guess_neg_axes2 = factor.convection_axes2.face_heat_flux_neg();
                }

                /** @brief Фабрика конвективного члена. */
                const Convection_t factor;
                /** @brief Положительная часть теплового потока по первой оси (поток вправо/вниз). */
                Field_t cur_guess_pos_axes1;
                /** @brief Положительная часть теплового потока по второй оси. */
                Field_t cur_guess_pos_axes2;
                /** @brief Отрицательная часть теплового потока по первой оси (поток влево/вверх). */
                Field_t cur_guess_neg_axes1;
                /** @brief Отрицательная часть теплового потока по второй оси. */
                Field_t cur_guess_neg_axes2;
            };

            namespace FullImplicit
            {
                /**
                 * @brief Полностью неявный решатель уравнения теплопереноса на двумерной сетке.
                 * @details Собирает разреженную матрицу и правую часть методом контрольных объёмов
                 *          с учётом временного, диффузионного, конвективного членов и члена
                 *          Джоуля–Томсона. Решает линейную систему на каждом временном шаге.
                 * @tparam Grid2D_t Тип двумерной сетки.
                 * @tparam Capacity_t Тип нелинейного временного члена (теплоёмкость).
                 * @tparam Laplace_t Тип нелинейного диффузионного члена (теплопроводность).
                 * @tparam Convection_t Тип нелинейного конвективного члена (тепловые потоки массы).
                 * @tparam BC_t Тип граничных условий (HeatBC).
                 * @tparam JT_t Тип члена Джоуля–Томсона (JT или EmptyJT).
                 */
                template <
                    typename Grid2D_t,
                    typename Capacity_t,
                    typename Laplace_t,
                    typename Convection_t,
                    typename BC_t,
                    typename JT_t>
                struct FullImplicitSolver : public GPN::EqSolver::BaseNonlinearSolver
                {
                    using Base = GPN::EqSolver::BaseNonlinearSolver;

                    using Base::A;
                    using Base::rhs;

                    /**
                     * @brief Конструктор полностью неявного решателя.
                     * @param time_factor Нелинейный временной член (теплоёмкость, перемещается).
                     * @param laplace_factor Нелинейный диффузионный член (теплопроводность, перемещается).
                     * @param convection_factor Нелинейный конвективный член (перемещается).
                     * @param jt_factor Член Джоуля–Томсона (перемещается).
                     * @param grid Двумерная сетка расчётной области.
                     * @param initial_state Начальное поле температуры во всей области 0 <= r <= R_ext.
                     * @param bc Граничные условия задачи теплопереноса.
                     * @param current_moment Момент времени в начале текущего шага интегрирования.
                     */
                    FullImplicitSolver(
                        Capacity_t &&time_factor,
                        Laplace_t &&laplace_factor,
                        Convection_t &&convection_factor,
                        JT_t &&jt_factor,
                        const cptr<Grid2D_t> grid,
                        const auto &initial_state,
                        const BC_t &bc,
                        const RealType current_moment)
                        : Base{
                              initial_state,
                              grid->mesh_size(),
                              grid->first_coord().mesh_size(),
                              grid->second_coord().mesh_size(),
                              current_moment},
                          time_factor{std::move(time_factor)},
                          laplace_factor{std::move(laplace_factor)},
                          convection_factor{std::move(convection_factor)},
                          jt_factor{std::move(jt_factor)},
                          grid{grid},
                          bc{bc}
                    {
                        assert(A_size == grid->mesh_size());
                    }

                    /**
                     * @brief Выполняет одну нелинейную итерацию: сборку матрицы, правой части,
                     *        применение граничных условий и решение линейной системы.
                     * @return Обновлённое поле температуры после решения системы.
                     */
                    auto iterate_once()
                    {
                        time_factor.iterative_divide_by_time_step(Base::guess);
                        laplace_factor.set_cur_guess(Base::guess);
                        convection_factor.set_start(Base::guess);

                        assemble_matrix();
                        assemble_RHS();
                        Base::applyBC(bc, grid);
                        return solve_linear_problem();
                    }

                    /**
                     * @brief Продвигает решение на временной шаг @p tau.
                     * @details Инициализирует нелинейные коэффициенты, устанавливает граничные условия,
                     *          выполняет одну нелинейную итерацию и сохраняет результат как текущее состояние.
                     * @param tau Размер временного шага (должен быть > 0).
                     */
                    void advance(const RealType tau)
                    {
                        assert(tau > 0.0);
                        // set capacity value and its derivative
                        // for the current guess.
                        // divide capacity factors by dt
                        time_factor.start_divide_by_time_step(tau);
                        jt_factor.init(tau);
                        laplace_factor.set_start(Base::guess);
                        convection_factor.set_start(Base::guess);
                        // update nonlinear boundary conditions
                        bc.set_bc_type(cur_time, tau);
                        const auto tmp = iterate_once();
                        Base::overall_guess = tmp; // copy assignment: keeps data() pointer stable so guess Map stays valid

                        // save the last guess
                        Base::state.cur_state = Base::guess;
                        Base::cur_time += tau;
                    }

                    /**
                     * @brief Собирает разреженную матрицу системы методом контрольных объёмов.
                     * @details Обходит все контрольные объёмы (включая угловые и граничные),
                     *          формирует список триплетов и устанавливает матрицу A.
                     */
                    void assemble_matrix()
                    {
                        // vector for the sparse matrix coefficients
                        TripletContainer tripletList;
                        tripletList.reserve(5ll * A_size);

                        // using Eigen::placeholders;
                        const auto sz1{Base::first_coord_size - 1ll};
                        const auto sz2{Base::second_coord_size - 1ll};

                        const auto &tau_factor{time_factor.init_guess_by_dt};
                        const auto &D1{laplace_factor.cur_guess_axes1};
                        const auto &D2{laplace_factor.cur_guess_axes2};
                        assert(D1.rows() == sz1);
                        assert(D1.cols() == sz2 + 1ll);
                        assert(D2.rows() == sz1 + 1ll);
                        assert(D2.cols() == sz2);
                        const GridNodeValues2D neg_axes1{D1 - convection_factor.cur_guess_neg_axes1.middleRows(1ll, sz1)};
                        const GridNodeValues2D pos_axes1{D1 + convection_factor.cur_guess_pos_axes1.middleRows(1ll, sz1)};
                        const GridNodeValues2D neg_axes2{D2 - convection_factor.cur_guess_neg_axes2.middleCols(1ll, sz2)};
                        const GridNodeValues2D pos_axes2{D2 + convection_factor.cur_guess_pos_axes2.middleCols(1ll, sz2)};

                        auto main_diag_coeffs{tau_factor};
                        main_diag_coeffs.topRows(sz1) += neg_axes1;
                        main_diag_coeffs.bottomRows(sz1) += pos_axes1;
                        main_diag_coeffs.leftCols(sz2) += neg_axes2;
                        main_diag_coeffs.rightCols(sz2) += pos_axes2;
                        // boundary convection: south/north boundary fluxes
                        main_diag_coeffs.topRows(1) += convection_factor.cur_guess_pos_axes1.topRows(1);
                        main_diag_coeffs.bottomRows(1) -= convection_factor.cur_guess_neg_axes1.bottomRows(1);
                        // boundary convection: west/east boundary fluxes
                        main_diag_coeffs.leftCols(1) += convection_factor.cur_guess_pos_axes2.leftCols(1);
                        main_diag_coeffs.rightCols(1) -= convection_factor.cur_guess_neg_axes2.rightCols(1);

                        {
                            const auto row{0ll};
                            { // top-left cell
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                            }
                            { // internal cols of top row
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                            }
                            { // top-right cell
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                            }
                        }
                        {
                            for (auto row{1ll}; row < tau_factor.rows() - 1ll; ++row)
                            {
                                { // leftmost col, internal rows
                                    const auto col{0ll};
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                                { // internal cells
                                    for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                    {
                                        const ptrdiff_t l{grid->to_linear(row, col)};
                                        tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                        tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                        tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                        tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                        tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                    }
                                }
                                { // rightmost col, internal rows
                                    const auto col{tau_factor.cols() - 1ll};
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                }
                            }
                        }
                        {
                            const auto row{tau_factor.rows() - 1ll};
                            { // bottom-left cell
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                            }
                            { // internal cols of bottom row
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                            }
                            { // bottom-right cell
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                            }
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
                        Base::A = Eigen::SparseMatrix<RealType>{
                            // ctor for matrix
                            Base::A_size,
                            Base::A_size};

                        // nmbr of nonzeros in A is less than 5 diagonals
                        // for pure diffusional equation
                        Base::A.reserve(Base::A_size * 5ll);

                        A.setFromTriplets(tripletList.begin(), tripletList.end());
                    }

                    /**
                     * @brief Собирает правую часть системы.
                     * @details Вычисляет вклад временного члена (C/dt * T_n) и члена Джоуля–Томсона.
                     */
                    void assemble_RHS()
                    {
                        Base::rhs = (time_factor.init_guess_by_dt.array() * Base::guess.array()
                                    + jt_factor.values().array())
                                        .reshaped()
                                        .matrix();

                        assert(std::all_of(
                            rhs.cbegin(),
                            rhs.cend(),
                            [](const auto &v)
                            {
                                return !std::isnan(v) && !std::isinf(v);
                            }));
                    }

                    /**
                     * @brief Доступ к накопленному решению (история времён и состояний).
                     */
                    struct Solution
                    {
                        /**
                         * @brief Конструктор, принимающий ссылки на внешние векторы.
                         * @param times Вектор моментов времени.
                         * @param states Вектор двумерных состояний поля температуры.
                         */
                        Solution(
                            const std::vector<RealType> &times,
                            const std::vector<State::State2D> &states)
                            : times{times}, states{states}
                        {
                        }

                        /**
                         * @brief Возвращает последнюю пару (время, состояние).
                         * @return Пара из последнего момента времени и соответствующего состояния.
                         */
                        auto back() const
                        {
                            return std::pair{times.back(), states.back()};
                        }

                        /** @brief Ссылка на вектор моментов времени. */
                        const std::vector<RealType> &times;
                        /** @brief Ссылка на вектор двумерных состояний поля температуры. */
                        const std::vector<State::State2D> &states;
                    };

                    /**
                     * @brief Возвращает объект Solution с доступом к истории решения.
                     * @return Объект Solution, содержащий ссылки на time_moments и states.
                     */
                    Solution solution() const
                    {
                        return {time_moments, states};
                    }

                protected:
                    /** @brief Граничные условия задачи теплопереноса. */
                    BC_t bc;
                    /** @brief Нелинейный временной член (обновляется на каждом временном шаге). */
                    NonlinearTemporalTerm<Capacity_t> time_factor;
                    /** @brief Нелинейный диффузионный член (обновляется на каждом временном шаге). */
                    NonlinearLaplaceTerm<Laplace_t> laplace_factor;
                    /** @brief Нелинейный конвективный член (обновляется на каждом временном шаге). */
                    NonlinearConvectionTerm<Convection_t> convection_factor;
                    /** @brief Член Джоуля–Томсона (EmptyJT для PointGas). */
                    JT_t jt_factor;
                    /** @brief Двумерная сетка расчётной области (владелец памяти сетки). */
                    const cptr<Grid2D_t> grid;
                };
            } // FullImplicitSolver
        } // Heat
    } // EqSolver
} // GPN