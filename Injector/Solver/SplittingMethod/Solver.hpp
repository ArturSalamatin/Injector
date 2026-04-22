/**
 * @file Solver.hpp
 * @brief Решатель задачи теплопереноса методом покомпонентного расщепления (метод расщепления по направлениям).
 * @details Реализует симметричную схему Янга–Писмена: на каждом шаге по времени последовательно решаются
 *          четыре набора 1D задач (Y, X, X, Y) с шагом tau/2 каждая. Используется для задач с конвективным
 *          переносом тепла в скважине (слабосжимаемая жидкость).
 */

#pragma once

#include <vector>
#include <tuple>
#include <cassert>

#include <Eigen/Dense>
#include <Eigen/Core>
#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids1D.hpp>
#include <Injector/Properties/PhysicalField.hpp>

#include <Injector/Solver/CapacityTerm.hpp>
#include <Injector/Solver/SplittingMethod/SplitX.hpp>
#include <Injector/Solver/SplittingMethod/SplitY.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace SplittingMethod
        {
            /**
             * @brief Решатель задачи теплопереноса методом покомпонентного расщепления.
             * @details Применяет симметричную схему Янга–Писмена (Y→X→X→Y) для 2D уравнения
             *          теплопереноса с ёмкостным, диффузионным и конвективным членами.
             *          Каждый набор 1D задач решается независимо (параллельно через OpenMP).
             * @tparam Grid_t Тип двумерной расчётной сетки.
             * @tparam Capacity_t Тип ёмкостного коэффициента с методом values().
             * @tparam ConvectionTermFactory_t Тип фабрики конвективного теплового потока.
             */
            template <
                typename Grid_t,
                typename Capacity_t,
                typename ConvectionTermFactory_t>
            struct Solver
            {
                /** @brief Тип объекта граничных условий. */
                using BC_t = BoundaryConditions::GeneralBC;


                /** @brief Изменяемое одномерное отображение Eigen поверх произвольного буфера. */
                using Map1D =
                    Eigen::Map<
                        Eigen::ArrayX<RealType>>;
                /** @brief Неизменяемое одномерное отображение Eigen. */
                using cMap1D =
                    Eigen::Map<
                        const Eigen::ArrayX<RealType>>;

                /** @brief Тип шага для отображения с нестандартным шагом (stride). */
                using Stride_t = Eigen::InnerStride<Eigen::Dynamic>;

                /** @brief Неизменяемое одномерное отображение Eigen с произвольным шагом в памяти. */
                using cMap1D_Stride =
                    Eigen::Map<
                        const Eigen::VectorX<RealType>,
                        Eigen::Unaligned,
                        Stride_t>;

                /** @brief Изменяемое одномерное отображение Eigen с произвольным шагом в памяти. */
                using Map1D_Stride =
                    Eigen::Map<
                        Eigen::VectorX<RealType>,
                        Eigen::Unaligned,
                        Stride_t>;

                /** @brief Тип вектора правой части 1D задачи. */
                using RHS_t = Eigen::VectorX<RealType>;

                /**
                 * @brief Конструктор решателя методом расщепления по направлениям.
                 * @tparam LaplaceFactor_t Тип лапласова коэффициента (теплопроводность).
                 * @param laplace_factor Лапласов коэффициент на гранях контрольных объёмов.
                 * @param grid Указатель на двумерную расчётную сетку.
                 * @param time_factor Ёмкостной коэффициент уравнения.
                 * @param convection_factory Фабрика конвективного теплового потока (по ссылке).
                 * @param initial_state Начальное состояние температурного поля.
                 * @param bc Объект граничных условий.
                 * @param initial_moment Начальный момент времени.
                 */
                template <
                    typename LaplaceFactor_t>
                Solver(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid_t> grid,
                    const Capacity_t &time_factor,
                    ConvectionTermFactory_t &convection_factory,
                    const State::State2D &initial_state,
                    const BC_t &bc,
                    RealType initial_moment)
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

                /**
                 * @brief Сохраняет текущее состояние температурного поля и момент времени в историю.
                 */
                void save_state()
                {
                    time_moments.push_back(cur_time);
                    states.emplace_back(state);
                }

                /** @brief Конструктор копирования. */
                Solver(const Solver &) = default;
                /** @brief Конструктор перемещения (не генерирует исключений). */
                Solver(Solver &&) noexcept = default;

                /**
                 * @brief Создаёт решатель из объекта фабрики.
                 * @tparam Factory_t Тип фабрики, предоставляющей grid, capacity, laplace_factor, initial_state, bc, initial_moment.
                 * @param factory Фабрика с параметрами решателя.
                 * @return Новый объект Solver, инициализированный из фабрики.
                 */
                template <typename Factory_t>
                static auto set_from_factory(const Factory_t &factory)
                {
                    return Solver{
                        factory.grid, factory.capacity,
                        factory.laplace_factor,
                        factory.initial_state,
                        factory.bc, factory.initial_moment};
                }

                // template <typename Coefs_t>
                // struct EquationView
                // {
                //     using Matrix_t = Eigen::SparseMatrix<RealType>;
                //     EquationView(Matrix_t &A,
                //                  RealType &rhs,
                //                  const ptrdiff_t diag_id,
                //                  const Coefs_t &neib_ids)
                //         : matrix{A}, rhs{rhs},
                //           diag_id{diag_id},
                //           neib_ids{neib_ids}
                //     {
                //         assert(matrix.cols() > 1ll);
                //         for (const auto id : neib_ids)
                //         {
                //             assert(id >= 0ll);
                //             assert(id < matrix.cols() * matrix.cols());
                //         }
                //     }

                //     Matrix_t &matrix;
                //     RealType &rhs;
                //     const ptrdiff_t diag_id;
                //     const Coefs_t &neib_ids;

                //     void set_type_I(const RealType val)
                //     {
                //         // set diagonal value = 1.0
                //         matrix.coeffRef(diag_id, diag_id) = 1.0;
                //         // set non-diagonal values = 0.0
                //         for (const auto id : neib_ids)
                //             matrix.coeffRef(diag_id, id) = 0.0;
                //         //  set rhs = val to satisfy: 1.0*T = val
                //         rhs = val;
                //     }
                //     void add_rhs_type_II(const RealType val)
                //     {
                //         // add the given flux to the rhs
                //         rhs += val;
                //     }
                // };

                /**
                 * @brief Выполняет один шаг интегрирования по времени методом расщепления.
                 * @details Применяет симметричную схему Янга–Писмена: решает 1D задачи
                 *          последовательно в порядке Y→X→X→Y с половинным шагом tau/2.
                 *          Конвективный поток обновляется перед каждым шагом.
                 * @param tau Полный шаг по времени.
                 */
                void advance(RealType tau)
                {
                    convection_factory.set_flow_field(cur_time, tau);
                    //    convection_factory.set_boundary_conditions(t0, t1);

                    // tau_factor multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    Eigen::ArrayXX<RealType> tau_factor{
                        time_factor.Divide(tau / 2.0)};

// assert(false && "Fix set_vals method");


                    // solve a set of 1D problems in y-direction, for various x-coords
                //    bc.set_vals(time_moments.back() + tau / 4.0);
                    solve_split_y(tau_factor.data());

                    // solve a set of 1D problems in x-direction, for various y-coords
                //    bc.set_vals(time_moments.back() + tau / 2.0);
                    solve_split_x(tau_factor.data());

                    // solve a set of 1D problems in x-direction, for various y-coords
                //    bc.set_vals(time_moments.back() + tau * 3.0 / 4.0);
                    solve_split_x(tau_factor.data());

                    // solve a set of 1D problems in y-direction, for various x-coords
                //    bc.set_vals(time_moments.back() + tau);
                    solve_split_y(tau_factor.data());

                    cur_time += tau;
                }

                /**
                 * @brief Результат численного интегрирования: история временных моментов и температурных полей.
                 */
                struct Solution
                {
                    /**
                     * @brief Конструктор результата.
                     * @param times Ссылка на вектор сохранённых временных моментов.
                     * @param states Ссылка на вектор сохранённых температурных состояний.
                     */
                    Solution(
                        const std::vector<RealType> &times,
                        const std::vector<State::State2D> &states)
                        : times{times}, states{states}
                    {
                    }

                    /**
                     * @brief Возвращает последний момент времени и соответствующее температурное поле.
                     * @return Пара (время, State2D) последнего сохранённого шага.
                     */
                    auto back() const
                    {
                        return std::pair{times.back(), states.back()};
                    }

                    /** @brief Ссылка на вектор сохранённых временных моментов. */
                    const std::vector<RealType> &times;
                    /** @brief Ссылка на вектор сохранённых температурных состояний. */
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
                /**
                 * @brief Решает набор 1D задач вдоль второй координаты (для каждой строки первой координаты).
                 * @details Параллельно (OpenMP) для каждой строки i формирует 1D матрицу, применяет
                 *          конвективный член схемой «upwind» и граничные условия, затем решает SparseLU.
                 * @param tau_factor Указатель на данные поля ёмкостного коэффициента, делённого на tau/2.
                 */
                void solve_split_x(const RealType *const tau_factor)
                {
                    // nmbr of nodes in the 1D problem
                    ptrdiff_t chunk_size = second_coord_size;
                    // stride in a 1D layout of 2D unknown temperature values
                    ptrdiff_t stride_size = first_coord_size;
                    // to be provided to Eigen::Map
                    Stride_t stride{stride_size};

                    const auto &split_flow_field{
                        convection_factory.get_heat_flow_in_axes2()};

 #pragma omp parallel for // num_threads(16) schedule(dynamic)
                    //   take every line along x-direction. A line per y-node
                    //  It is a row of 2D grid representation
                    for (std::ptrdiff_t i = 0; i < first_coord_size; ++i)
                    {
                        // memory chunk in capacity-container, corresponding to x-line
                        const auto time_factor =
                            cMap1D_Stride{
                                tau_factor + i,
                                chunk_size, stride};

                        // memory chunk in temperature, corresponding to x-line
                        auto data =
                            Map1D_Stride{
                                state.cur_state.data() + i,
                                chunk_size, stride};

                        // right handside of Au = b problem
                        // source is only assumed in the last split step
                        RHS_t rhs{
                            (data.array() * time_factor.array()).matrix()};

                        // Laplace term
                        SpMatrix A{splitX.LaplaceTerm(i)};
                        // cumulative term
                        A.diagonal() = A.diagonal() + time_factor;
                        // convection term
                        const auto &temp_flow{split_flow_field.row(i).matrix()};
                        // negative flow values
                        const auto flow_plus{((temp_flow.array() + temp_flow.array().abs()) / 2.0)};
                        assert(flow_plus.cols() == second_coord_size + 1ll);
                        assert(std::all_of(flow_plus.cbegin(), flow_plus.cend(), [](const RealType v)
                                           { return v >= 0.0; }));
                        // positive flow values
                        const auto flow_minus{(temp_flow.array() - temp_flow.array().abs()) / 2.0};
                        assert(flow_minus.cols() == second_coord_size + 1ll);
                        assert(std::all_of(flow_minus.cbegin(), flow_minus.cend(), [](const RealType v)
                                           { return v <= 0.0; }));

                        // const auto &flow{split_flow_field.row(i).head(second_coord_size).matrix().transpose()};
                        // exclude rightmost edge

                        A.diagonal() = 
                            (A.diagonal() + 
                            (flow_plus.matrix().head(second_coord_size) - 
                            flow_minus.matrix().tail(second_coord_size)).transpose())
                            .eval();

                        // exclude leftmost and rightmost edges
                        for (auto idx{1ll}; idx < A.rows(); ++idx)
                            A.coeffRef(idx, idx - 1ll) -= flow_plus(idx);
                        // exclude leftmost and rightmost edges
                        for (auto idx{0ll}; idx < A.rows() - 1ll; ++idx)
                            A.coeffRef(idx, idx + 1ll) += flow_minus(idx + 1ll);

                        // BC
                        applyBC_split_x(A, rhs, i);
                        // update current state
                        data = solve_linear_problem(A, rhs);
                    }
                }

                /**
                 * @brief Решает набор 1D задач вдоль первой координаты (для каждого столбца второй координаты).
                 * @details Параллельно (OpenMP) для каждого столбца j формирует 1D матрицу, применяет
                 *          конвективный член схемой «upwind» и граничные условия, затем решает SparseLU.
                 * @param tau_factor Указатель на данные поля ёмкостного коэффициента, делённого на tau/2.
                 */
                void solve_split_y(const RealType *const tau_factor)
                {
                    const auto &split_flow_field{
                        convection_factory.get_heat_flow_in_axes1()};

#pragma omp parallel for
                    // take every line along x-direction. A line per y-node.
                    // It is a col of 2D grid representation
                    for (std::ptrdiff_t j = 0; j < second_coord_size; ++j)
                    {
                        // memory chunk in capacity-container, corresponding to x-line
                        const auto time_factor =
                            cMap1D{
                                tau_factor + first_coord_size * j,
                                first_coord_size};

                        // memory chunk in temperature, corresponding to x-line
                        auto data =
                            Map1D{
                                state.cur_state.data() + first_coord_size * j,
                                first_coord_size};

                        const auto source = 0.0;
                        // cMap1D{
                        //     properties->source_vol_f.data() + first_coord_size * j,
                        //     first_coord_size};

                        // right handside of Au = b problem
                        RHS_t rhs{(data * time_factor + source).matrix()};

                        // Laplace term
                        SpMatrix A{splitY.LaplaceTerm(j)};
                        // cumulative term
                        A.diagonal() = A.diagonal() + time_factor.matrix();
                        // convection term
                        const auto &temp_flow{split_flow_field.col(j).matrix()};
                        // negative flow values
                        const auto flow_plus{(temp_flow.array() + temp_flow.array().abs()) / 2.0};
                        assert(flow_plus.rows() == first_coord_size + 1ll);
                        assert(std::all_of(flow_plus.cbegin(), flow_plus.cend(), [](const RealType v)
                                           { return v >= 0.0; }));
                        // positive flow values
                        const auto flow_minus{(temp_flow.array() - temp_flow.array().abs()) / 2.0};
                        assert(flow_minus.rows() == first_coord_size + 1ll);
                        assert(std::all_of(flow_minus.cbegin(), flow_minus.cend(), [](const RealType v)
                                           { return v <= 0.0; }));

                        // const auto &flow{split_flow_field.col(j).head(first_coord_size).matrix()};
                        // exclude leftmost edge

                        A.diagonal() = 
                            A.diagonal() + 
                            flow_plus.matrix().head(first_coord_size) - 
                            flow_minus.matrix().tail(first_coord_size);
                        // exclude leftmost and rightmost edges
                        for (auto idx{1ll}; idx < A.rows(); ++idx)
                            A.coeffRef(idx, idx - 1ll) -= flow_plus(idx);
                        // exclude leftmost and rightmost edges
                        for (auto idx{0ll}; idx < A.rows() - 1ll; ++idx)
                            A.coeffRef(idx, idx + 1ll) += flow_minus(idx + 1ll);
                        // BC
                        applyBC_split_y(A, rhs, j);

                        // update current state
                        data = solve_linear_problem(A, rhs);
                    }
                }

                /** @brief Объект для сборки лапласова члена вдоль второй координаты. */
                const SplitX splitX;
                /** @brief Объект для сборки лапласова члена вдоль первой координаты. */
                const SplitY splitY;
                /** @brief Объект граничных условий. */
                BC_t bc;
                /** @brief Ёмкостной член, умноженный на объёмы контрольных объёмов. */
                const TemporalTerm time_factor;
                /** @brief Текущий момент времени интегрирования. */
                double cur_time;
                /** @brief Ссылка на фабрику конвективного теплового потока (обновляется на каждом шаге). */
                ConvectionTermFactory_t &convection_factory;
                /** @brief Указатель на расчётную сетку (удерживает объект в памяти). */
                const cptr<Grid_t> grid;
                /** @brief Число узлов по первой (вертикальной) координате сетки. */
                const std::ptrdiff_t first_coord_size;
                /** @brief Число узлов по второй (радиальной) координате сетки. */
                const std::ptrdiff_t second_coord_size;
                /** @brief Текущее состояние температурного поля. */
                State::State2D state;
                /** @brief История сохранённых температурных состояний. */
                std::vector<State::State2D> states;
                /** @brief Временные моменты, соответствующие сохранённым состояниям. */
                std::vector<RealType> time_moments;

            protected:
                /** @brief Объект SparseLU для решения 1D СЛАУ. */
                Eigen::SparseLU<SpMatrix> lu;

                /**
                 * @brief Решает 1D линейную СЛАУ Ax = b методом SparseLU.
                 * @param A Разреженная 1D матрица системы.
                 * @param b Вектор правой части.
                 * @return Вектор решения x.
                 */
                Eigen::VectorXd solve_linear_problem(
                    const SpMatrix &A,
                    const Eigen::VectorX<RealType> &b)
                {
                    // A.makeCompressed();
                    Eigen::SparseLU<SpMatrix> lu;
                    lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                    lu.factorize(A);
                    return lu.solve(b);
                }

                /**
                 * @brief Применяет граничные условия к 1D задаче вдоль второй координаты (западная и восточная грани).
                 * @param A 1D разреженная матрица для конкретной строки i.
                 * @param b Вектор правой части 1D задачи.
                 * @param i Индекс строки (первая координата), для которой применяются условия.
                 */
                void applyBC_split_x(SpMatrix &A, RHS_t &b, ptrdiff_t i)
                {
                    {
                        const auto neibs{std::array<ptrdiff_t, 1ull>{1ll}};
                        EquationView view{A, b(0ll), 0ll, neibs};
                        bc.set_west_val(view, i);
                    }
                    {
                        const std::ptrdiff_t n{A.outerSize() - 1ll};
                        const auto neibs{std::array<ptrdiff_t, 1ull>{n - 1ll}};
                        EquationView view{A, b(n), n, neibs};
                        bc.set_east_val(view, i);
                    }
                }

                /**
                 * @brief Применяет граничные условия к 1D задаче вдоль первой координаты (южная и северная грани).
                 * @param A 1D разреженная матрица для конкретного столбца j.
                 * @param b Вектор правой части 1D задачи.
                 * @param j Индекс столбца (вторая координата), для которого применяются условия.
                 */
                void applyBC_split_y(SpMatrix &A, RHS_t &b, ptrdiff_t j)
                {
                    {
                        const auto neibs{std::array<ptrdiff_t, 1ull>{1ll}};
                        EquationView view{A, b(0ll), 0ll, neibs};
                        bc.set_south_val(view, j);
                    }
                    {
                        const std::ptrdiff_t n{A.outerSize() - 1ll};
                        const auto neibs{std::array<ptrdiff_t, 1ull>{n - 1ll}};
                        EquationView view{A, b(n), n, neibs};
                        bc.set_north_val(view, j);
                    }
                }
            };
        } // SplittingMethod
    } // EqSolver
} // GPN