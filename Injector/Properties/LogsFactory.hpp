#pragma once

#include <cassert>
#include <cmath>
#include <numbers>
#include <iterator>
#include <algorithm>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/Factory.hpp>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>

namespace GPN
{
    namespace Logs
    {
        struct IsPermeableFactory
        {
            template <typename Grid_t>
            IsPermeableFactory(const Grid_t &grid)
                : IsPermeableFactory{
                      Logs::RawDataFactory::generate_is_permeable(
                          grid.dual_stencils),
                      grid}
            {
            }

            template <typename Container_t, typename Grid_t>
            IsPermeableFactory(const Container_t &is_permeable, const Grid_t &grid)
                : is_permeable{
                      create(is_permeable, grid)}
            {
            }

            template <typename Container_t, typename Grid_t>
            static IsPermeable create(const Container_t &is_permeable, const Grid_t &grid)
            {
                return IsPermeable{
                    StepPropertyGrid{
                        StepProperty{
                            is_permeable},
                        grid}};
            }

            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            IsPermeable is_permeable;
        };

        struct IsGhostLayerFactory
        {
            static IsGhostLayer create(
                const Logs::IsPermeable &is_permeable,
                const Logs::IsPerforated &is_perforated)
            {
                assert(is_perforated.size() == is_permeable.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated(i) == 0.0) ||
                        (is_perforated(i) == 1.0));
                    assert(
                        (is_perforated(i) == 0.0) ||
                        ((is_perforated(i) == 1.0) && (is_permeable(i) == 1.0)));
                }

                size_t predicate = 0ull;
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    if ((is_perforated(i) == 0.0) &&
                        (is_permeable(i) == 1.0))
                    {
                        ++predicate;
                    }
                }
                // assume one or none ghost layers
                assert(predicate <= 1ull);

                return IsGhostLayer{
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (is_permeable.log_vals - is_perforated.log_vals).eval()},
                        is_permeable.grid}};
            }
        };

        struct IsPerforatedFactory
        {
            template <typename Grid_t>
            static IsPerforated create(
                const auto &is_perforated,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                assert(is_perforated.size() == is_permeable.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated[i] == 0.0) ||
                        (is_perforated[i] == 1.0));
                    assert(
                        (is_perforated[i] == 0.0) ||
                        ((is_perforated[i] == 1.0) && (is_permeable[i] == 1.0)));
                }

                // size_t predicate = 0ull;
                // for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                // {
                //     if ((is_perforated[i] == 0.0) &&
                //         (is_permeable[i] == 1.0))
                //     {
                //         ++predicate;
                //     }
                // }
                // assert(predicate <= 1ull);

                // at least one perforated layer must exist
                assert(std::any_of(is_perforated.cbegin(), is_perforated.cend(), [](const RealType v)
                                   { return v == 1.0; }));

                return IsPerforated{
                    StepPropertyGrid{
                        StepProperty{
                            is_perforated},
                        grid}};
            }

            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            IsPerforated is_permeable;
        };

        struct IsDamagedFactory
        {
            template <typename Grid_t>
            static IsDamaged create(
                const auto &cross_flows,
                const auto &is_perforated,
                const Grid_t &grid)
            {
                StepPropertyContainer
                    // the data and logs are assumed to be interpolated
                    // on a finer grid
                    is_damaged{StepPropertyContainer::Zero(grid.mesh_size())};

                for (const auto &cf : cross_flows.cross_flow_data)
                {
                    const auto from_id{cf.from_id};
                    if (is_perforated[from_id] == 0.0)
                        is_damaged[from_id] = 1.0;
                }

                assert(is_perforated.size() == is_damaged.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated[i] == 0.0) ||
                        (is_perforated[i] == 1.0));
                    assert(
                        (is_damaged[i] == 0.0) ||
                        (is_damaged[i] == 1.0));
                    assert(
                        ((is_perforated[i] == 0.0) && ((is_damaged[i] == 0.0) || (is_damaged[i] == 1.0))) ||
                        ((is_perforated[i] == 1.0) && (is_damaged[i] == 0.0))); // is_damaged ignores perforated cells
                }

                // at least one perforated layer is expected
                // assert(std::any_of(is_perforated.cbegin(), is_perforated.cend(), [](const RealType v)
                //                    { return v == 1.0; }));

                return IsDamaged{
                    StepPropertyGrid{
                        StepPropertyContainer{
                            is_damaged},
                        grid}};
            }

            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            IsPerforated is_permeable;
        };

        struct MediumCompressibilityFactory
        {
            template <typename Grid_t>
            static MediumCompressibility create(
                const auto &medium_compressibility,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            medium_compressibility},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        struct PermeabilityFactory
        {
            template <typename Grid_t>
            static Permeability create(
                const auto &permeability,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            permeability},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        struct PorosityFactory
        {
            static Porosity create(
                const auto &porosity,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            porosity},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        struct GeothermaFactory
        {
            /// @brief Create geotherma based on values table interpolation
            /// @param nodes Reference z-nodes for geotherma table
            /// @param vals Reference t-values for geotherma
            /// @param z_top Coordinate of the top
            /// @param q_grid Mesh nodes for temperature calculation
            /// @return
            static Geotherma create(
                const auto &nodes,
                const auto &vals,
                const RealType z_top,
                const auto &q_grid)
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            interpolate(
                                nodes, vals, z_top, q_grid.mesh_nodes)},
                        q_grid}};
            }

            /// @brief Create const-value geotherms
            /// @param val Const temperature value
            /// @param q_grid Mesh nodes for temperature calculation
            /// @return
            static Geotherma create(
                const RealType val,
                const auto &q_grid)
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(q_grid.mesh_nodes.size(), val),
                        q_grid}};
            }

        private:
            static RealType interpolate_node(
                const auto &nodes, const auto &vals, RealType q_node, ptrdiff_t &left)
            {
                assert(left >= 0ll);
                // iterator to the point which is above the "node" value
                const auto it = std::upper_bound(nodes.cbegin() + left, nodes.cend(), q_node);
                const ptrdiff_t dist = std::distance(nodes.cbegin(), it);
                left = dist - 1ll;
                const ptrdiff_t right{dist};

                return (vals[right] - vals[left]) / (nodes[right] - nodes[left]) * (q_node - nodes[left]) + vals[left];
            }
            static auto interpolate(
                const auto &nodes, const auto &vals, const RealType z_top, const auto &q_nodes)
            {
                StepPropertyContainer out(q_nodes.size());
                assert(nodes.size() >= 2ull);
                assert(nodes.front() <= q_nodes.minCoeff());
                assert(nodes.back() >= q_nodes.maxCoeff());
                for (auto i{1ull}; i < nodes.size(); ++i)
                    assert(nodes[i] > nodes[i - 1ll]);

                ptrdiff_t left{0ll};
                for (auto i{0ll}; i < q_nodes.size(); ++i)
                {
                    out(i) = interpolate_node(
                        nodes, vals, z_top + q_nodes[i], left);
                }
                return out;
            }
        };

        template <typename Fluid_t, typename Grid_t>
        struct HydrostaticPressureFactory
        {
            HydrostaticPressureFactory(
                const RealType z_ref,
                const Fluid_t &fluid,
                const Grid_t &grid_z,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure)
                : fluid{fluid},
                  grid_z{grid_z},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure}
            {
                assert(z_ref_id >= 0ll);
            }

            const Fluid_t &fluid;
            const Grid_t &grid_z;
            const RealType z_ref;
            const ptrdiff_t z_ref_id;

            /// @brief Create log of hydrostatic pressure based on Gravity and z-grid
            /// @param P_bot Bottomhole pressure
            /// @return
            HydrostaticPressure create(
                const RealType P_bot) const
            {
                const auto rho_ref{get_density_ref(P_bot)};
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (rho_ref * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot},
                        grid_z}};
            }

            /// @brief Create log of hydrostatic pressure with explicit temperature at z_ref
            /// @param T_ref Temperature at reference point
            /// @param P_bot Bottomhole pressure at reference point
            /// @return
            HydrostaticPressure create(
                const RealType T_ref, const RealType P_bot) const
            {
                const auto rho_ref{fluid.density(PointTD::T{T_ref}, PointTD::P{P_bot})};
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (rho_ref * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot},
                        grid_z}};
            }

            /// @brief Create const-value pressure log
            /// @param P_bot Const pressure value
            /// @return
            HydrostaticPressure create_const(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(grid_z.mesh_nodes.size(), P_bot),
                        grid_z}};
            }

        private:
            const GridNodeValues2D &overall_temperature;
            const GridNodeValues2D &overall_pressure;

            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                             { return v > z_ref; })};

                return std::distance(grid.begin(), it)-1ll;
            }

            RealType get_density_ref(const RealType P_bot) const
            {
                if constexpr (std::is_arithmetic_v<std::decay_t<decltype(fluid.density)>>)
                    return fluid.density;
                else
                    return fluid.density(PointTD::T{overall_temperature(z_ref_id, 0ll)}, PointTD::P{P_bot});
            }
        };

        template <typename Grid_t>
        struct HydrostaticPressureFactory<PhasePropertiesJT, Grid_t>
        {
            HydrostaticPressureFactory(
                const RealType z_ref,
                const PhasePropertiesJT &fluid,
                const Grid_t &grid_z)
                : fluid{fluid},
                  grid_z{grid_z},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)}
            {
                assert(z_ref_id >= 0ll);
            }

            const PhasePropertiesJT &fluid;
            const Grid_t &grid_z;
            const RealType z_ref;
            const ptrdiff_t z_ref_id;

            HydrostaticPressure create(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (fluid.density * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot},
                        grid_z}};
            }

            HydrostaticPressure create_const(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(grid_z.mesh_nodes.size(), P_bot),
                        grid_z}};
            }

        private:
            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                             { return v > z_ref; })};
                return std::distance(grid.begin(), it) - 1ll;
            }
        };

        template <typename Fluid_t, typename Grid_t>
        struct AdamovPressureFactory
        {
            template <typename CrossFlow_t>
            AdamovPressureFactory(
                const RealType z_ref,
                const Fluid_t &fluid,
                const Grid_t &grid_z,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure,
                const CrossFlow_t &cross_flow,
                const RealType rho_m,
                const RealType p_m,
                const RealType d,
                const RealType f)
                : fluid{fluid},
                  grid_z{grid_z},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure},
                  rho_m{rho_m},
                  p_m{p_m},
                  d{d},
                  f{f},
                  rho_s{cross_flow.rho_s}
            {
                assert(z_ref_id >= 0ll);
            }

            const Fluid_t &fluid;
            const Grid_t &grid_z;
            const RealType z_ref;
            const ptrdiff_t z_ref_id;
            const RealType rho_m;
            const RealType p_m;
            const RealType d;
            const RealType f;
            const RealType rho_s;

            /// @brief Create log of pressure using Adamov formula above z_ref
            ///        and hydrostatic law below z_ref
            /// @param P_bot Bottomhole pressure at z_ref
            /// @param Q_bot Mass flow rate at z_ref [kg/s]
            /// @return
            AdamovPressure create(
                const RealType P_bot,
                const RealType Q_bot) const
            {
                const auto Q_s{Q_bot / rho_s};
                const auto alpha{rho_m * Gravity::value() / p_m};
                constexpr auto pi{std::numbers::pi};
                const auto beta{8.0 * f * rho_s * rho_s / (std::pow(d, 5) * pi * pi) * p_m / rho_m};

                const auto &z{grid_z.mesh_nodes};
                StepPropertyContainer pressure(z.size());

                for (ptrdiff_t i = 0; i < static_cast<ptrdiff_t>(z.size()); ++i)
                {
                    if (i < z_ref_id)
                    {
                        // Adamov formula: above z_ref
                        const auto dz{z[i] - z_ref};
                        const auto A{std::exp(2.0 * alpha * dz)};
                        const auto theta{(beta / alpha) * (A - 1.0)};
                        pressure[i] = std::sqrt(A * P_bot * P_bot + Q_s * Q_s * theta);
                    }
                    else
                    {
                        // Hydrostatic: below z_ref
                        const auto rho{get_density_ref(P_bot)};
                        pressure[i] = rho * Gravity::value() * (z[i] - z_ref) + P_bot;
                    }
                }

                return {StepPropertyGrid{pressure, grid_z}};
            }

        private:
            const GridNodeValues2D &overall_temperature;
            const GridNodeValues2D &overall_pressure;

            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                             { return v > z_ref; })};
                return std::distance(grid.begin(), it) - 1ll;
            }

            RealType get_density_ref(const RealType P_bot) const
            {
                if constexpr (std::is_arithmetic_v<std::decay_t<decltype(fluid.density)>>)
                    return fluid.density;
                else
                    return fluid.density(PointTD::T{overall_temperature(z_ref_id, 0ll)}, PointTD::P{P_bot});
            }
        };

        namespace InternalUse
        {
            struct RateWeightsFactory
            {
                static InternalUse::RateWeights create(
                    const auto &weights,
                    const IsPermeable &is_permeable,
                    const auto &grid)
                {
                    return {
                        StepPropertyGrid{
                            StepProperty{
                                weights},
                            grid},
                        is_permeable};
                }
            };
        } // InternalUse

        struct SkinFactory
        {
            static SkinFactor create(
                const auto &skin,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            skin},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        struct ExtPressureFactory
        {
            static ExternalPressure create(
                const auto &pressure,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            pressure},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        struct HeatConductivityFactory
        {
            static HeatConductivity create(
                const auto &heat_conductivity,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            heat_conductivity},
                        grid}};
            }

            static MediumHeatConductivity create(
                const auto &porosity,
                const auto &solid_heat_conductivity,
                const auto &fluid,
                const auto &grid)
            {
                return create(
                    porosity * fluid.heat_conductivity + (1.0 - porosity) * solid_heat_conductivity, grid);
            }
        };

        struct SolidDensityFactory
        {
            static SolidDensity create(
                const auto &solid_density,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_density},
                        grid}};
            }
        };

        struct ThermalDiffusivityFactory
        {
            static ThermalDiffusivity create(
                const auto &capacity,
                const auto &conductivity,
                const auto &grid)
            {
                return {StepPropertyGrid{
                            StepProperty{conductivity / capacity}},
                        grid};
            }
        };

        struct SolidSpecificHeatCapacityFactory
        {
            static SolidSpecificHeatCapacity create(
                const auto &solid_specific_heatcapacity,
                const auto &grid)
            {
                assert(solid_specific_heatcapacity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_specific_heatcapacity},
                        grid}};
            }
        };

        struct SolidVolumetricHeatCapacityFactory
        {
            static SolidVolumetricHeatCapacity create(
                const auto &solid_volumetric_heatcapacity,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_volumetric_heatcapacity},
                        grid}};
            }

            static SolidVolumetricHeatCapacity create(
                const auto &density,
                const auto &heat_capacity,
                const auto &grid)
            {
                return {
                    SolidDensityFactory::create(density, grid),
                    SolidSpecificHeatCapacityFactory::create(heat_capacity, grid)};
            }
        };

        struct MediumHeatVolumetricCapacityFactory
        {
            static MediumHeatVolumetricCapacity create(
                const auto &porosity,
                const auto &solid_vol_heatcapacity,
                const auto &fluid,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            porosity * fluid.volumetric_heat_capacity +
                            (1.0 - porosity) * solid_vol_heatcapacity},
                        grid}};
            }

            static MediumHeatVolumetricCapacity create(
                const auto &porosity,
                const auto &solid_density,
                const auto &solid_heat_capacity,
                const auto &fluid,
                const auto &grid)
            {
                return create(porosity, solid_density * solid_heat_capacity, fluid, grid);
            }
        };

        struct RFPFactory
        {
            template <typename T, typename Container_t>
            static auto create_from_container(
                const Container_t &rfp,
                const Logs::IsPermeable &is_permeable)
            {
                return T{
                    StepPropertyGrid{{rfp}, is_permeable.grid},
                    is_permeable};
            }
        };

        struct WFPFactory
        {
            template <typename T, typename Container_t>
            static auto create_from_container(
                const Container_t &wfp,
                const Logs::IsPerforated &is_perforated)
            {
                return T{
                    StepPropertyGrid{{wfp}, is_perforated.grid},
                    is_perforated};
            }
        };

        struct HydrodynamicLogsFactory : public IsPermeableFactory
        {
            template <typename Grid_t>
            HydrodynamicLogsFactory(const Grid_t &grid)
                : HydrodynamicLogsFactory{IsPermeableFactory{grid}, grid}
            {
            }

            template <typename Grid_t>
            HydrodynamicLogsFactory(
                const IsPermeableFactory &is_permeable_factory,
                const Grid_t &grid)
                : HydrodynamicLogsFactory{
                      is_permeable_factory,
                      RawDataFactory::generate_porosity(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_permeability(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_ext_pressure(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_skin(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      grid}
            {
            }

            HydrodynamicLogsFactory(
                const IsPermeableFactory &is_permeable_factory,
                const auto &porosity,
                const auto &permeability,
                const auto &ext_pressure,
                const auto &skin,
                const auto &grid)
                : IsPermeableFactory{is_permeable_factory},
                  permeability{
                      StepPropertyGrid{
                          StepProperty{permeability},
                          grid},
                      is_permeable_factory.is_permeable},
                  porosity{
                      StepPropertyGrid{
                          StepProperty{porosity},
                          grid},
                      is_permeable_factory.is_permeable},
                  ext_pressure{
                      StepPropertyGrid{
                          StepProperty{ext_pressure},
                          grid},
                      is_permeable_factory.is_permeable},
                  skin{
                      StepPropertyGrid{
                          StepProperty{skin},
                          grid},
                      is_permeable_factory.is_permeable}
            {
            }

            template <typename Container_t, typename Grid_t>
            HydrodynamicLogsFactory(
                const Container_t &is_permeable,
                const Container_t &porosity,
                const Container_t &permeability,
                const Container_t &ext_pressure,
                const Container_t &skin,
                const Grid_t &grid)
                : HydrodynamicLogsFactory{
                      IsPermeableFactory{is_permeable, grid},
                      porosity, permeability, ext_pressure, skin,
                      grid}
            {
            }

            const Permeability permeability;
            const Porosity porosity;
            const ExternalPressure ext_pressure;
            const SkinFactor skin;
        };

        struct HeatLogsFactory
        {
            template <typename Container_t, typename Grid_t>
            HeatLogsFactory(
                const Container_t &conductivity,
                const Grid_t &grid)
                : conductivity{
                      Logs::StepPropertyGrid{
                          Logs::StepProperty{
                              conductivity},
                          grid}}
            {
            }

            const HeatConductivity conductivity;
        };
    } // Logs
} // GPN