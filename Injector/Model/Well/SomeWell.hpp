/** @file SomeWell.hpp
 * @brief Базовый шаблонный класс скважины для слабосжимаемого флюида (жидкостная скважина).
 * @details Описывает класс SomeWell, управляющий хранением и обновлением профилей потоков
 * (RFP, WFP, вертикальный поток в цементе и трубе), историей решения и индексом продуктивности.
 */
#pragma once

#include <vector>
#include <numeric>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>

#include <Injector/Solver/State1D.hpp>

namespace GPN
{
    namespace Wells
    {
        /** @brief Базовый шаблонный класс скважины (жидкостная скважина, несжимаемый флюид).
         * @details Наследует CrossFlow_t и добавляет хранение двумерных полей потоков,
         * истории решения, индекса продуктивности и вспомогательных методов.
         * @tparam History_t тип истории режимов работы скважины
         * @tparam Grid2D_t тип двумерной сетки коллектора
         * @tparam CrossFlow_t базовый тип поперечного перетока (CrossFlows или Well_Explicit)
         */
        template <
            typename History_t,
            typename Grid2D_t,
            typename CrossFlow_t>
        struct SomeWell : public CrossFlow_t
        {
            /** @brief Псевдоним базового класса CrossFlow_t. */
            using Base = CrossFlow_t;

            /** @brief Контейнер одномерных профилей решения на промежуточных временных срезах. */
            struct Solution1D
            {
                /** @brief Конструктор с резервированием памяти по размеру истории.
                 * @param history указатель на объект истории режимов работы
                 */
                Solution1D(const auto history)
                {
                    times.reserve(history->size());

                    rfp.reserve(history->size());
                    wfp.reserve(history->size());
                    verticle_cement_flow.reserve(history->size());
                    verticle_well_flow.reserve(history->size());
                    well_pressure.reserve(history->size());
                }

                /** @brief Моменты времени, в которые сохранены профили. */
                std::vector<RealType> times;
                /** @brief Одномерный профиль RFP на призабойной поверхности. */
                std::vector<EqSolver::State::State1D> rfp;
                /** @brief Одномерный профиль WFP на внутренней стенке трубы. */
                std::vector<EqSolver::State::State1D> wfp;
                /** @brief Одномерный профиль вертикального потока в цементном зазоре. */
                std::vector<EqSolver::State::State1D> verticle_cement_flow;
                /** @brief Одномерный профиль вертикального потока внутри трубы. */
                std::vector<EqSolver::State::State1D> verticle_well_flow;
                /** @brief Одномерный профиль давления вдоль скважины. */
                std::vector<EqSolver::State::State1D> well_pressure;
            };
            /** @brief Контейнер точечных данных решения (забойное давление и дебит) на каждом шаге. */
            struct SolutionPoint
            {
                /** @brief Конструктор с резервированием памяти (10 записей на каждый режим истории).
                 * @param history указатель на объект истории режимов работы
                 */
                SolutionPoint(const auto history)
                    : z_ref{history->z_ref}
                {
                    times.reserve(10 * history->size());
                    bottom_pressure.reserve(10 * history->size());
                    bottom_rate.reserve(10 * history->size());
                }
                /** @brief Моменты времени, в которые сохранены данные. */
                std::vector<RealType> times;
                /** @brief Забойное давление (Па) по временным шагам. */
                std::vector<RealType> bottom_pressure;
                /** @brief Дебит (м³/с или кг/с) по временным шагам. */
                std::vector<RealType> bottom_rate;
                /** @brief Вертикальная координата опорной точки скважины, м. */
                const RealType z_ref;

                /** @brief Сформировать матрицу выходных данных: время, давление (бар), дебит.
                 * @return матрица Nx3: столбцы — время (с), давление (бар), дебит
                 */
                const auto output() const
                {
                    Eigen::ArrayXX<RealType> out(static_cast<ptrdiff_t>(times.size()), 3ll);
                    for(auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, 0ll) = times[row];
                        out(row, 1ll) = bottom_pressure[row]/1E5;
                        out(row, 2ll) = bottom_rate[row];
                    }
                    return out;
                }
            };

            /** @brief История одномерных профилей решения. */
            Solution1D solution1D;
            /** @brief История точечных данных забойного давления и дебита. */
            SolutionPoint solutionPoint;

            /** @brief Конструктор базового класса скважины.
             * @param rock_field_props свойства пород (проницаемость, вязкость, проницаемость)
             * @param well_base объект поперечного перетока с весовыми профилями
             * @param history указатель на историю режимов работы
             * @param grid2D_rocks двумерная сетка коллектора, вне цемента
             */
            SomeWell(
                const LiquidProperties::Rocks::RocksProps<Grid2D_t> &
                    rock_field_props,
                const CrossFlow_t &well_base,
                const cptr<History_t> history,
                const cptr<Grid2D_t> grid2D_rocks)
                : Base{well_base},
                  grid2D_rocks{grid2D_rocks},
                  flow_axes1_value{
                      FaceValuesContainer::Zero(
                          grid2D_rocks->first_coord().mesh_size() + 1ll,
                          Grid2D_t::l_margin)},
                  flow_axes2_value{
                      FaceValuesContainer::Zero(
                          grid2D_rocks->first_coord().mesh_size(),
                          Grid2D_t::l_margin + 1ll)},
                  history{history},
                  PI{set_productivity_index(rock_field_props, grid2D_rocks)},
                  rock_field_props{rock_field_props},
                  is_permeable{rock_field_props.base_hydrodynamics.is_permeable},
                  bottom_pressure{0.0},
                  bottom_rate{0.0},
                  solution1D{history},
                  solutionPoint{history},
                  well_pressure{StepPropertyContainer::Constant(grid2D_rocks->first_coord().mesh_size(), 0.0)}
            {
                static_assert(Grid2D_t::l_margin == 3ll);

                assert(std::all_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v >= 0.0; }));
                assert(std::any_of(PI.cbegin(), PI.cend(), [](const RealType v)
                                   { return v > 0.0; }));
            }

            /** @brief Обновить поля потоков скважины и записать данные в историю решения.
             * @param t текущее время, с
             * @param t_step размер временного шага, с
             * @param vert_well_flow вертикальный поток внутри трубы скважины
             * @param vert_cem_flow вертикальный поток в цементном кольцевом зазоре
             * @param wfp поток на внутренней стенке трубы (WFP)
             * @param rfp поток на призабойной поверхности (RFP)
             * @param p_bot забойное давление, Па
             * @param q_bot суммарный дебит на забое, объемный для LowCompressible, массовый для GasProducer
             * @param well_p профиль давления вдоль скважины
             */
            void set_well_flow_field(
                double t, RealType t_step,
                const auto &vert_well_flow,
                const auto &vert_cem_flow,
                const auto &wfp,
                const auto &rfp,
                const auto p_bot,
                const auto q_bot,
                const auto well_p)
            {
                const_cast<RealType &>(bottom_pressure) = p_bot;
                const_cast<RealType &>(bottom_rate) = q_bot;
                const_cast<StepPropertyContainer &>(well_pressure) = well_p;

                // set verticle flux
                flow_axes1_value.col(0ll) = vert_well_flow;
                flow_axes1_value.col(1ll) = 0.0;
                flow_axes1_value.col(2ll) = vert_cem_flow;

                // set radial flux
                flow_axes2_value.col(0ll) = 0.0;
                flow_axes2_value.col(1ll) = wfp;
                flow_axes2_value.col(2ll) = wfp;
                flow_axes2_value.col(3ll) = rfp;
#pragma region PUSH-TO-SOLUTION
                {
                    const auto mid_time{history->get_current_record().mid_time};
                    if ((t < mid_time) && (t + t_step > mid_time))
                    {
                        solution1D.times.push_back(t + t_step / 2.0);
                        solution1D.rfp.emplace_back(RFP());
                        solution1D.wfp.emplace_back(WFP());
                        solution1D.verticle_cement_flow.emplace_back(verticle_cement_flow());
                        solution1D.verticle_well_flow.emplace_back(verticle_well_flow());
                        solution1D.well_pressure.emplace_back(well_pressure);
                    }
                    solutionPoint.times.push_back(t + t_step);
                    solutionPoint.bottom_pressure.push_back(bottom_pressure);
                    solutionPoint.bottom_rate.push_back(bottom_rate);
                }
#pragma endregion
            }

            /** @brief Получить вертикальную координату опорной точки скважины.
             * @return координата z_ref из объекта истории, м
             */
            const RealType z_ref() const
            {
                return history->z_ref;
            }

#pragma region WELL-PARAMS-OF-INTEREST
            /** @brief Получить профиль потока на призабойной поверхности (RFP). */
            const auto RFP() const
            {
                return flow_axes2_value.col(3ll);
            }
            /** @brief Получить профиль потока на внутренней стенке трубы (WFP). */
            const auto WFP() const
            {
                return flow_axes2_value.col(1ll);
            }
            /** @brief Получить вертикальный поток в цементном кольцевом зазоре. */
            const auto verticle_cement_flow() const
            {
                return flow_axes1_value.col(2ll);
            }
            /** @brief Получить вертикальный поток внутри трубы скважины. */
            const auto verticle_well_flow() const
            {
                return flow_axes1_value.col(0ll);
            }
            /** @brief Забойное давление, Па. */
            const RealType bottom_pressure;
            /** @brief Суммарный дебит на забое (м³/с или кг/с). */
            const RealType bottom_rate;
            /** @brief Профиль давления вдоль скважины. */
            const StepPropertyContainer well_pressure;
#pragma endregion

            /** @brief Поле потоков по вертикальным граням (axes1). */
            FaceValuesContainer flow_axes1_value;
            /** @brief Поле потоков по радиальным граням (axes2). */
            FaceValuesContainer flow_axes2_value;
            /** @brief Двумерная сетка коллектора. */
            const cptr<Grid2D_t> grid2D_rocks;
            /** @brief Индекс продуктивности по слоям: 2*pi*k*h/ln(r_coll/r_sf). */
            const StepPropertyContainer PI;
            /** @brief Указатель на историю режимов работы скважины. */
            const cptr<History_t> history;
            /** @brief Свойства породы (подвижность, проницаемость). */
            const LiquidProperties::Rocks::RocksProps<Grid2D_t> &
                rock_field_props;
            /** @brief Индикатор проницаемых слоёв. */
            const Logs::IsPermeable &is_permeable;

        protected:
            /** @brief Вычислить постоянный множитель индекса продуктивности: 2*pi*k*h/ln(r_coll/r_sf).
             * @param rock_field_props свойства пород (подвижность на гранях)
             * @param grid2D_rocks двумерная сетка коллектора
             * @return вектор значений индекса продуктивности по слоям
             */
            static auto set_productivity_index(
                const LiquidProperties::Rocks::RocksProps<Grid2D_t> &rock_field_props,
                const ptr<const Grid2D_t> grid2D_rocks)
            {
                // center of cell next to the well
                const auto r3{grid2D_rocks->second_coord().mesh_nodes(0ll)};
                // sandface
                const auto r2_face{grid2D_rocks->second_coord().dual_nodes(0ll)};
                const auto two_pi{2.0 * std::numbers::pi_v<RealType>};
                const auto is_permeable{rock_field_props.base_hydrodynamics.is_permeable.log_vals};

                Eigen::ArrayX<RealType> out{
                    two_pi / std::log(r3 / r2_face) *
                    rock_field_props.mobility_axes2.col(Grid2D_t::l_margin) *
                    grid2D_rocks->first_coord().volumes()};

                for (auto row{0ll}; row < grid2D_rocks->first_coord().mesh_size(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                        out(row) = 0.0;
                }
                return out;
            }

            /** @brief Вычислить профиль RFP по закону Дарси: RFP = PI * (p_wf - p_coll).
             * @param well_pres_prof профиль давления вдоль скважины
             * @param collector_pressure поле давления в коллекторе
             * @return объект Logs::RFP с вычисленным профилем
             */
            const auto set_RFP(
                const auto &well_pres_prof,
                const auto &collector_pressure) const
            {
                return Logs::RFPFactory::create_from_container<Logs::RFP>(
                    StepPropertyContainer{(
                                              PI * (well_pres_prof -
                                                    collector_pressure.col(0ll)))
                                              .eval()},
                    is_permeable);
            }

            template <typename HistoryRecord_t>
            const auto &get_RFP(const HistoryRecord_t &record) const
            {
                return Base::rfp;
            }
            template <typename HistoryRecord_t>
            const auto &get_WFP(const HistoryRecord_t &record) const
            {
                return Base::wfp;
            }
            template <typename HistoryRecord_t>
            const auto &get_verticle_cement_flow(const HistoryRecord_t &record) const
            {
                return Base::verticle_flux_in_cement;
            }
            template <typename HistoryRecord_t>
            const auto &get_verticle_well_flow(const HistoryRecord_t &record) const
            {
                return Base::verticle_flux_in_well;
            }
        };
    } // Wells
} // GPN