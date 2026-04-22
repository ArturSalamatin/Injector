/** @file WellReservoirFlowProfileControl.hpp
 * @brief Модель скважины с управлением по профилю притока из пласта (жидкостная скважина).
 * @details Реализует граничное условие второго рода на призабойной поверхности:
 * поток = rfp_weight * rate. Давление вычисляется из сопротивления пласта.
 */
#pragma once

#include <cassert>
#include <limits>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Well/DefaultWellNmerics.hpp>
#include <Injector/Model/Well/SomeWell.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Properties/Logs.hpp>

#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace Wells
    {
        namespace ResFlowProfileControl
        {
#pragma region BOUNDARY-CONDITION
            /** @brief Функтор граничных условий для управления по профилю притока из пласта.
             * @details На призабойной поверхности задаётся граничное условие второго рода:
             * поток = rfp_weight(z) * rate. На внешнем контуре — условие первого рода.
             * @tparam History_t тип истории режимов работы
             * @tparam Grid2D_t тип двумерной сетки коллектора
             */
            template <typename History_t, typename Grid2D_t>
            struct RFPControlFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
            {
                /** @brief Конструктор функтора граничных условий профиля притока.
                 * @param history указатель на историю режимов работы
                 * @param ext_pressure давление на внешнем контуре
                 * @param rfp log_vals из контейнера Logs::RFP_weights (весовой профиль)
                 * @param is_permeable индикатор проницаемых слоёв
                 * @param grid_ptr сетка коллектора снаружи призабойной поверхности
                 */
                RFPControlFunctorBC(
                    const ptr<const History_t> history,
                    const Logs::ExternalPressure &ext_pressure,
                    const StepPropertyContainer &rfp,
                    const Logs::IsPermeable &is_permeable,
                    const ptr<const Grid2D_t> grid_ptr)
                    : BoundaryConditions::GeneralBC::BCFunctorBase{},
                      history{history},
                      ext_pressure{ext_pressure},
                      grid_ptr{grid_ptr},
                      rfp{Logs::RFPFactory::create_from_container<Logs::RFP_weights>(
                          rfp, is_permeable)}
                {
                    static_assert(Grid2D_t::l_margin == 3ll);
                    assert(std::abs(this->rfp.log_vals.sum() - 1.0) < 1e-12);
                }

                BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                                         const BCType bc_type) const override
                {
                    // sandface
                    if (r == grid_ptr->second_coord().dual_front())
                    {
                        assert(bc_type == BCType::second);
                        const auto out{rfp(z_id) * history->rate()};
                        return BC_descriptor::BC_II(out);
                        //    return out;
                    }
                    // external contour
                    if (r == grid_ptr->second_coord().dual_back())
                    {
                        assert(bc_type == BCType::first);
                        return BC_descriptor::BC_I(ext_pressure(z_id));
                        //    return ext_pressure(z_id);
                    }

                    assert(false);
                    throw std::runtime_error("Wrong radial coordinate in BC.");
                }

                BC_descriptor operator()(const RealType z, const ptrdiff_t, const RealType,
                                         const BCType bc_type) const override
                {
                    // boundary conditions are set exactly at domain boundaries
                    assert((z == grid_ptr->first_coord().dual_front()) || (z == grid_ptr->first_coord().dual_back()));
                    // assume zero diffusion flux in hydrodynamic equation
                    assert(bc_type == BCType::second);
                    return BC_descriptor::BC_II(0.0);
                    //    return 0.0;
                }

            protected:
                /** @brief Давление на внешнем контуре коллектора. */
                const Logs::ExternalPressure &ext_pressure;
                /** @brief Указатель на двумерную сетку коллектора. */
                const ptr<const Grid2D_t> grid_ptr;
                /** @brief Весовой профиль притока на призабойной поверхности (нормированный). */
                const Logs::RFP_weights rfp;
                /** @brief Указатель на историю режимов работы. */
                const ptr<const History_t> history;
            };

            /** @brief Объект граничных условий для управления по профилю притока из пласта. */
            struct RFPControlBC : public BoundaryConditions::GeneralBC
            {
                /** @brief Конструктор объекта граничных условий.
                 * @tparam Grid2D_t тип двумерной сетки
                 * @param grid указатель на двумерную сетку
                 * @param functor функтор граничных условий
                 */
                template <typename Grid2D_t>
                RFPControlBC(const cptr<Grid2D_t> &grid,
                             const ptr<const BCFunctorBase> functor)
                    : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second}
                {
                    bc_types[east_id] = BoundaryCondition::BCType::first;
                    east_bc_type = std::vector<BoundaryCondition::BCType>(grid->first_coord().mesh_size(), bc_types[east_id]);
                }
                void set_bc_type(const RealType t)
                {
                    this->t = t;
                }
            };
#pragma endregion

            template <
                typename History_t,
                typename Fluid_t,
                typename Grid2D_t,
                typename CrossFlow_t>
            /** @brief Скважина с управлением по профилю притока из пласта (жидкостная скважина).
             * @details Использует явно заданный весовой профиль RFP и граничное условие второго рода.
             * Давление на призабойной поверхности вычисляется как p_coll + rate * resistivity.
             * @tparam History_t тип истории режимов работы
             * @tparam Fluid_t тип флюида
             * @tparam Grid2D_t тип двумерной сетки коллектора
             * @tparam CrossFlow_t базовый тип поперечного перетока
             */
            struct WellReservoirFlowProfileControl
                : public DefaultWellNumerics<0ll>,
                  public SomeWell<History_t, Grid2D_t, CrossFlow_t>
            {
                /** @brief Псевдоним базового класса SomeWell. */
                using Base = SomeWell<History_t, Grid2D_t, CrossFlow_t>;

                using functor_type = RFPControlFunctorBC<History_t, Grid2D_t>;
                using hydro_bc_type = RFPControlBC;
                using grid_type = Grid2D_t;

                template <
                    typename Grid2D_t,
                    typename Capacity_t,
                    typename ConvectionTermFactory_t,
                    typename BC_t>
                using solver_type =
                    EqSolver::FullImplicit::Solver<
                        Grid2D_t, Capacity_t, ConvectionTermFactory_t, BC_t>;

                /** @brief Указатель на объект граничных условий гидродинамики. */
                const ptr<const hydro_bc_type> hydro_bc;

                /** @brief Конструктор скважины с управлением по профилю притока.
                 * @param rock_field_props свойства пород коллектора
                 * @param well_base объект поперечного перетока с весовым профилем RFP
                 * @param history указатель на историю режимов работы
                 * @param fluid флюид (для гидростатики)
                 * @param grid2D_rocks двумерная сетка коллектора
                 */
                WellReservoirFlowProfileControl(
                    const LiquidProperties::Rocks::RocksProps<Grid2D_t> &
                        rock_field_props,
                    const CrossFlow_t &well_base,
                    const cptr<History_t> history,
                    const Fluid_t &fluid,
                    const cptr<Grid2D_t> grid2D_rocks)
                    : Base{rock_field_props, well_base, history, grid2D_rocks},
                      resistivity{set_resistivity(rock_field_props, well_base, grid2D_rocks)},
                      hydro_bc{
                          std::make_shared<const hydro_bc_type>(
                              grid2D_rocks,
                              std::make_shared<const functor_type>(
                                  history, rock_field_props.base_hydrodynamics.ext_pressure,
                                  well_base.rfp, rock_field_props.base_hydrodynamics.is_permeable,
                                  grid2D_rocks))},
                      hydrostatic_factory{history->z_ref, fluid, grid2D_rocks->first_coord()},
                      fluid{fluid}
                {
                    assert(std::abs(well_base.rfp.sum() - 1.0) < 1e-12);
                    assert(std::abs(well_base.wfp.sum() - 1.0) < 1e-12);
                }

                template <typename HistoryRecord_t>
                StepPropertyContainer get_pressure_at_sandface(
                    const HistoryRecord_t &record,
                    const auto &collector_pressure) const
                {
                    return collector_pressure.col(0ll) + record.rate * resistivity;
                }
                template <typename HistoryRecord_t>
                const auto get_RFP(const HistoryRecord_t &record) const
                {
                    return Base::rfp * record.rate;
                }

                template <typename HistoryRecord_t>
                void set_well_flow_field(
                    double t, RealType t_step, 
                    const HistoryRecord_t &record,
                    const auto &collector_pressure)
                {
                    const auto rfp_{get_RFP(record)};
                    const auto wfp_{get_WFP(record)};
                    const auto vert_cem_flow_{get_verticle_cement_flow(record)};
                    const auto vert_well_flow_{get_verticle_well_flow(record)};
                    const auto well_p{hydrostatic_factory.create(std::numeric_limits<RealType>::quiet_NaN())};
                    Base::set_well_flow_field(
                        t, t_step,
                        vert_well_flow_,
                        vert_cem_flow_,
                        wfp_, rfp_, 
                        std::numeric_limits<RealType>::quiet_NaN(), 
                        get_total_bottomhole_rate(record, collector_pressure),
                        well_p.log_vals);
                }

                /** @brief Флюид (для гидростатики). */
                const Fluid_t &fluid;
                /** @brief Фабрика гидростатического профиля давления вдоль скважины. */
                const Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>
                    hydrostatic_factory;

            protected:
                template <typename HistoryRecord_t>
                const auto get_WFP(const HistoryRecord_t &record) const
                {
                    return Base::wfp * record.rate;
                }
                template <typename HistoryRecord_t>
                const auto get_verticle_cement_flow(const HistoryRecord_t &record) const
                {
                    return Base::verticle_flux_in_cement * record.rate;
                }
                template <typename HistoryRecord_t>
                const auto get_verticle_well_flow(const HistoryRecord_t &record) const
                {
                    return Base::verticle_flux_in_well * record.rate;
                }


                
                template <typename HistoryRecord_t>
                RealType get_total_bottomhole_rate(
                    const HistoryRecord_t &record,
                    const auto & /*collector_pressure*/) const
                {
                    return record.rate;
                }

            private:
                /** @brief Вычислить сопротивление пласта по слоям: resistivity = rfp / PI.
                 * @param rock_field_props свойства пород коллектора
                 * @param well скважинный объект с весовым профилем rfp
                 * @param grid2D_rocks двумерная сетка коллектора
                 * @return вектор сопротивлений по слоям
                 */
                static auto set_resistivity(
                    const LiquidProperties::Rocks::RocksProps<Grid2D_t> &rock_field_props,
                    const CrossFlow_t &well,
                    cptr<Grid2D_t> grid2D_rocks)
                {
                    const auto r3{grid2D_rocks->second_coord().mesh_nodes(0ll)};
                    const auto r2_face{grid2D_rocks->second_coord().dual_nodes(0ll)};
                    const auto two_pi{2.0 * std::numbers::pi_v<RealType>};
                    const auto is_permeable{rock_field_props.base_hydrodynamics.is_permeable.log_vals};

                    Eigen::ArrayX<RealType> out{well.rfp / (two_pi / std::log(r3 / r2_face) *
                                                            rock_field_props.mobility_axes2.col(Grid2D_t::l_margin) *
                                                            grid2D_rocks->first_coord().volumes())};

                    for (auto row{0ll}; row < grid2D_rocks->first_coord().mesh_size(); ++row)
                    {
                        if (is_permeable(row) == 0.0)
                            out(row) = 0.0;
                    }
                    return out;
                }

                /** @brief Сопротивление пласта по слоям (resistivity = rfp_weight / PI). */
                const StepPropertyContainer resistivity;
            };
        } // ResFlowProfileControl
    } // Wells
} // GPN