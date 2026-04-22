/** @file WellBottomHolePressureControl.hpp
 * @brief Модель газовой скважины с управлением по забойному давлению.
 * @details Реализует ньютоновское граничное условие второго рода на призабойной поверхности
 * с учётом подвижности газа. Профиль давления вычисляется по формуле Адамова.
 */
#pragma once

#include <cassert>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Well/GasWell/SomeWell.hpp>

#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>

#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/Solver/FullImplicit/SimpleIterationSolver.hpp>

namespace GPN
{
    namespace GasWells
    {
        namespace BHPControl
        {
#pragma region BOUNDARY-CONDITION
            /** @brief Функтор граничных условий для управления по забойному давлению (газовая скважина).
             * @details На западной границе (призабойная поверхность) задаётся ньютоновское
             * граничное условие второго рода: поток = PI*K*(p_wf - p_coll), где K = rho/mu.
             * Производная d(PI*K)/dP добавляется в главную диагональ якобиана.
             * Профиль давления p_wf(z) вычисляется фабрикой AdamovPressureFactory по Q_mass.
             * @tparam Well_t тип скважины (для связи с Q_mass)
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             */
            template <typename Well_t, typename History_t, typename Fluid_t, typename Grid2D_t>
            struct BHPFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                /** @brief Псевдоним фабрики давления по закону Адамова. */
                using AdamovPressureFactory_t =
                    Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;

                /** @brief Конструктор функтора граничных условий (BHP-управление, газ).
                 * @param history указатель на историю режимов работы
                 * @param ext_pressure давление на внешнем контуре
                 * @param well_pressure_factory фабрика профиля давления по закону Адамова
                 * @param Q_mass текущий суммарный массовый дебит, кг/с
                 * @param PI индекс продуктивности по слоям
                 * @param grid_ptr указатель на двумерную сетку
                 * @param collector_pressure отображение поля давления на сетку коллектора
                 * @param fluid газовый флюид
                 * @param collector_temperature отображение поля температуры на сетку коллектора
                 */
                BHPFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const AdamovPressureFactory_t &well_pressure_factory,
                    const RealType &Q_mass,
                    const StepPropertyContainer &PI,
                    const ptr<const Grid2D_t> grid_ptr,
                    const cMapGridNodeValues2D collector_pressure,
                    const Fluid_t &fluid,
                    const cMapGridNodeValues2D collector_temperature)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      well_pressure_factory{well_pressure_factory},
                      Q_mass{Q_mass},
                      PI{PI},
                      grid_ptr{grid_ptr},
                      pressure{collector_pressure},
                      fluid{fluid},
                      temperature{collector_temperature}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    // sandface: Newton-linearized BC_II with gas mobility
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);

                        const auto p_wf{well_pressure_factory.create(history->pressure(), Q_mass).log_vals(z_id)};
                        const auto T_val{PointTD::T{temperature(z_id, 0ll)}};
                        const auto P_val{PointTD::P{pressure(z_id, 0ll)}};
                        const auto K_val{fluid.K(T_val, P_val)};
                        const auto dK_dP{fluid.K.D_DP(T_val, P_val)};
                        const auto dp{p_wf - pressure(z_id, 0ll)};
                        // flux = PI * K * (p_wf - p), linearized:
                        // rhs contribution:       PI * K * dp
                        // -d(flux)/dP added to Jacobian diagonal: PI * (K - dp * dK/dP)
                        return BC_descriptor::BC_II_Newton(
                            PI(z_id) * K_val * dp,
                            PI(z_id) * (K_val - dp * dK_dP));
                    }
                    // external contour: BC_I
                    if (r == grid_ptr->second_coord().dual_back())
                    {
                        using namespace Eigen::placeholders;

                        assert(bc_type == BCType::first);
                        return BC_descriptor::BC_I(ext_pressure(z_id) - pressure(z_id, last));
                    }

                    assert(false);
                    throw std::runtime_error("Wrong radial coordinate in BC.");
                }

                BC_descriptor operator()(const RealType z, const ptrdiff_t, const RealType,
                                         const BCType bc_type) const override
                {
                    assert((z == grid_ptr->first_coord().dual_front()) || (z == grid_ptr->first_coord().dual_back()));
                    assert(bc_type == BCType::second);
                    return BC_descriptor::BC_II(0.0);
                }

            protected:
                /** @brief Указатель на историю режимов работы. */
                const ptr<const History_t> history;
                /** @brief Давление на внешнем контуре. */
                const Logs::ExternalPressure &ext_pressure;
                /** @brief Фабрика давления по закону Адамова. */
                const AdamovPressureFactory_t &well_pressure_factory;
                /** @brief Текущий суммарный массовый дебит (ссылка на изменяемое поле), кг/с. */
                const RealType &Q_mass;
                /** @brief Индекс продуктивности по слоям. */
                const StepPropertyContainer &PI;
                /** @brief Указатель на двумерную сетку коллектора. */
                const ptr<const Grid2D_t> grid_ptr;
                /** @brief Отображение поля давления на сетку коллектора. */
                const cMapGridNodeValues2D pressure;
                /** @brief Газовый флюид. */
                const Fluid_t &fluid;
                /** @brief Отображение поля температуры на сетку коллектора. */
                const cMapGridNodeValues2D temperature;
            };

            /** @brief Объект граничных условий для BHP-управления (газовая скважина).
             * @details Не добавляет дополнительных неизвестных к системе уравнений.
             */
            struct BHPControlBC : public BoundaryConditions::GeneralBC
            {
                /** @brief Псевдоним контейнера триплетов для сборки матрицы. */
                using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

                /** @brief Конструктор объекта граничных условий.
                 * @tparam Grid2D_t тип двумерной сетки
                 * @param grid указатель на двумерную сетку
                 * @param functor функтор граничных условий
                 */
                template <typename Grid2D_t>
                BHPControlBC(const cptr<Grid2D_t> &grid,
                             const ptr<const BCFunctorBase> functor)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(
                        grid->first_coord().mesh_size(), bc_types[east_id]);
                }

                void set_bc_type(const RealType cur_time, const RealType step)
                {
                    this->t = cur_time + step;
                    functor->update_state(cur_time, step);
                }

                constexpr static ptrdiff_t added_unknowns()
                {
                    return 0ll;
                }

                void set_triplet([[maybe_unused]] auto &)
                {
                }

                void set_rhs([[maybe_unused]] auto)
                {
                }
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            /** @brief Газовая скважина с управлением по забойному давлению.
             * @details Профиль давления вычисляется по закону Адамова. Q_mass обновляется
             * после сходимости Ньютона как сумма профиля RFP.
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип газового флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             * @tparam CrossFlow_t базовый тип поперечного перетока
             */
            struct WellBHPControl
                : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
            {
                /** @brief Псевдоним данного класса. */
                using This = WellBHPControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
                /** @brief Псевдоним базового класса SomeWell. */
                using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = BHPFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
                using hydro_bc_type = BHPControlBC;
                using pressure_bc_type = hydro_bc_type;
                using grid_type = Grid2D_t;

                template <
                    typename Grid2D_t_,
                    typename Capacity_t,
                    typename Laplace_t,
                    typename BC_t>
                using solver_type =
                    EqSolver::IterativeSolvers::SimpleIterationSolver<
                        Grid2D_t_, Capacity_t, Laplace_t, BC_t>;

                /** @brief Конструктор газовой скважины с BHP-управлением.
                 * @param core_logs данные кернового анализа
                 * @param well_base объект поперечного перетока
                 * @param history указатель на историю режимов работы
                 * @param fluid газовый флюид
                 * @param grid2D_rocks двумерная сетка коллектора
                 * @param overall_temperature полное поле температуры, К
                 * @param overall_pressure полное поле давления, Па
                 */
                WellBHPControl(
                    const Logs::Rocks::CoreSampleLogs<typename Base::Grid1D_t> &core_logs,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks,
                    const GPN::GridNodeValues2D &overall_temperature,
                    const GPN::GridNodeValues2D &overall_pressure)
                    : Base{core_logs, well_base, history, grid2D_rocks,
                           overall_temperature, overall_pressure, fluid},
                      well_pressure_factory{history->z_ref,
                                            fluid, grid2D_rocks->first_coord(),
                                            overall_temperature, overall_pressure,
                                            well_base,
                                            well_base.rho_m,
                                            well_base.p_m,
                                            well_base.d,
                                            well_base.f},
                      Q_mass_{0.0}
                {
                }

                auto boundary_condition_factory(auto guess) const
                {
                    return hydro_bc_type(
                        Base::grid2D_rocks,
                        std::make_shared<const functor_type>(
                            Base::history,
                            Base::ext_pressure,
                            well_pressure_factory,
                            Q_mass_,
                            Base::PI,
                            Base::grid2D_rocks,
                            guess,
                            Base::fluid,
                            Base::collector_temperature));
                }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &,
                    const auto &,
                    const auto &) const
                {
                    return well_pressure_factory.create(Base::history->pressure(), Q_mass_).log_vals
                           * Base::is_permeable.log_vals;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step,
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    // Update Q_mass after Newton convergence: rfp.sum() is total mass flow rate
                    Q_mass_ = Base::rfp.sum();

                    const auto well_pres_prof{
                        well_pressure_factory.create(Base::history->pressure(), Q_mass_).log_vals};
                    Base::set_flux(
                        Base::set_RFP(well_pres_prof, collector_pressure));

                    Base::set_well_flow_field(
                        t, t_step,
                        Base::get_verticle_well_flow(record),
                        Base::get_verticle_cement_flow(record),
                        Base::get_WFP(record),
                        Base::get_RFP(record),
                        Base::history->pressure(),
                        Q_mass_,
                        well_pres_prof);

                    Base::check_physical_consistency();
                }

                /** @brief Получить текущий суммарный массовый дебит.
                 * @return Q_mass после последней итерации Ньютона, кг/с
                 */
                RealType Q_mass() const { return Q_mass_; }

                /** @brief Фабрика профиля давления по закону Адамова. */
                const Logs::AdamovPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    well_pressure_factory;

            private:
                /** @brief Текущий суммарный массовый дебит (обновляется после сходимости), кг/с. */
                mutable RealType Q_mass_;
            };
        } // BHPControl
    } // GasWells
} // GPN
