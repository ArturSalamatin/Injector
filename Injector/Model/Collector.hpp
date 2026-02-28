#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

namespace GPN
{
    namespace Logs
    {
        namespace Rocks
        {
            struct IsPermeableLog
            {
                IsPermeableLog(
                    const auto &is_permeable_stencils,
                    const auto &grid)
                    : is_permeable{IsPermeableFactory::create(is_permeable_stencils, grid)}
                {
                    assert(is_permeable_stencils.size() == grid.mesh_size());
                }
                IsPermeable is_permeable;
            };
            
            template<typename Grid1D_t>
            struct CoreSampleLogs
            {
                CoreSampleLogs(
                    const auto &is_permeable_stencils,
                    const auto &is_perforated_stencils,
                    const auto &porosity_stencils,
                    const auto &permeability_stencils,
                    const Grid1D_t &grid)
                    : is_permeable{IsPermeableFactory::create(is_permeable_stencils, grid)},
                      is_perforated{IsPerforatedFactory::create(is_perforated_stencils, is_permeable_stencils, grid)},
                      permeability{PermeabilityFactory::create(permeability_stencils, is_permeable_stencils, grid)},
                      porosity{PorosityFactory::create(porosity_stencils, is_permeable_stencils, grid)},
                      is_permeable_stencils{is_permeable_stencils},
                      grid{grid}
                {
                    assert(is_permeable_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(porosity_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(permeability_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);

                    assert(is_permeable.size() == grid.dual_nodes.size() - 1ll);
                    assert(permeability.size() == grid.dual_nodes.size() - 1ll);
                    assert(porosity.size() == grid.dual_nodes.size() - 1ll);

                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (is_perforated(i) == 0.0) && (porosity(i) == 0.0) && (permeability(i) == 0.0)));
                    }
                }

                const IsPermeable is_permeable;
                const IsPerforated is_perforated;
                const Permeability permeability;
                const Porosity porosity;
                const LogValuesContainer is_permeable_stencils;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };

            template<typename Grid1D_t>
            struct HeatLogs
            {
                HeatLogs(
                    const auto &solid_density,
                    const auto &solid_specific_heatcapacity,
                    const auto &solid_heat_conductivity,
                    const auto &porosity,
                    const auto &fluid,
                    const Grid1D_t &grid)
                    : solid_density{
                          SolidDensityFactory::create(solid_density, grid)},
                      solid_specific_heatcapacity{
                        SolidSpecificHeatCapacityFactory::create(solid_specific_heatcapacity, grid)}, 
                        medium_heat_conductivity{HeatConductivityFactory::create(porosity, solid_heat_conductivity, fluid, grid)}, 
                        solid_heat_conductivity{HeatConductivityFactory::create(solid_heat_conductivity, grid)}, 
                        solid_vol_heatcapacity{SolidVolumetricHeatCapacityFactory::create(solid_density, solid_specific_heatcapacity, grid)}, 
                        medium_vol_heatcapacity{MediumHeatVolumetricCapacityFactory::create(porosity, solid_density, solid_specific_heatcapacity, fluid, grid)},
                      grid{grid}
                {
                    assert(solid_density.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_specific_heatcapacity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_heat_conductivity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(porosity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);

                    assert(this->solid_density.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_specific_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->medium_heat_conductivity.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_vol_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->medium_vol_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                }

                const SolidDensity solid_density;
                const SolidSpecificHeatCapacity solid_specific_heatcapacity;
                const HeatConductivity solid_heat_conductivity;
                const SolidVolumetricHeatCapacity solid_vol_heatcapacity;
                const HeatConductivity medium_heat_conductivity;
                const MediumHeatVolumetricCapacity medium_vol_heatcapacity;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };
        } // Rocks

        namespace Hydrodynamics
        {
            template<typename Grid1D_t>
            struct BaseHydrodynamics
                : public Rocks::CoreSampleLogs<Grid1D_t>
            {
                using Base = Rocks::CoreSampleLogs<Grid1D_t>;
                using Base::is_permeable;
                BaseHydrodynamics(
                    const Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const auto &medium_compressibility_stencils,
                    const auto &ext_pressure_stencils)
                    : Base{core_logs},
                      ext_pressure{ExtPressureFactory::create(
                          ext_pressure_stencils, core_logs.is_permeable_stencils, core_logs.grid)},
                      medium_compressibility{MediumCompressibilityFactory::create(
                          medium_compressibility_stencils, core_logs.is_permeable_stencils, core_logs.grid)},
                          grid{core_logs.grid}
                {
                    assert(ext_pressure_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(ext_pressure.size() == grid.dual_nodes.size() - 1ll);
                    assert(medium_compressibility_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(medium_compressibility.size() == grid.dual_nodes.size() - 1ll);
                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (ext_pressure(i) == 0.0)));
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (medium_compressibility(i) == 0.0)));
                    }
                }

                const ExternalPressure ext_pressure;
                const MediumCompressibility medium_compressibility;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };

            template<typename Grid1D_t>
            struct Hydrodynamics
                : public BaseHydrodynamics<Grid1D_t>
            {
                using Base = BaseHydrodynamics<Grid1D_t>;
                using Base::is_permeable_stencils;

                Hydrodynamics(
                    const BaseHydrodynamics<Grid1D_t> &base_hydrodynamics,
                    const auto &skin_stencils)
                    : BaseHydrodynamics{base_hydrodynamics},
                      skin{SkinFactory::create(skin_stencils, base_hydrodynamics.is_permeable_stencils, base_hydrodynamics.grid)},
                      grid{base_hydrodynamics.grid}
                {
                    assert(is_permeable_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(skin_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(skin.size() == grid.dual_nodes.size() - 1ll);
                }

                const SkinFactor skin;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };
        } // Hydrodynamics
    } // Logs

    namespace Properties
    {
        namespace Rocks
        {
            template <typename Grid2D_t>
            struct RocksProps
            {
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                RocksProps(
                    const Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t> &base_hydrodynamics,
                    const PhaseProperties& fluid,
                    const cptr<Grid2D_t> grid2D)
                    : RocksProps(
                          base_hydrodynamics,
                          base_hydrodynamics.medium_compressibility,
                          base_hydrodynamics.permeability,
                          fluid,
                          grid2D)
                {
                }

                Mobility<Grid2D_t>
                    mobility_axes1,
                    mobility_axes2;
                MediumCompressibility<Grid2D_t> medium_compressibility;
                const cptr<Grid2D_t> grid2D;

                const Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t> base_hydrodynamics;
 
            protected:
                RocksProps(
                    const /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/ auto &base_hydrodynamics,
                    const Logs::MediumCompressibility &a_medium_compressibility,
                    const Logs::Permeability &a_permeability,
                    const PhaseProperties& fluid,
                    const cptr<Grid2D_t> grid2D)
                    : RocksProps{
                          base_hydrodynamics,
                          FieldFactory::create(a_medium_compressibility, grid2D),
                          FieldFactory::create(a_permeability/fluid.viscosity, grid2D),
                          grid2D}
                {
                }

                RocksProps(
                    const /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/ auto &base_hydrodynamics,
                    const MediumCompressibility<Grid2D_t> &a_medium_compressibility,
                    const Mobility<Grid2D_t> &a_mobility,
                    const cptr<Grid2D_t> grid2D)
                    : base_hydrodynamics{base_hydrodynamics},
                      medium_compressibility{a_medium_compressibility},
                      mobility_axes1{
                          GridNodeValues2D::Zero(
                              grid2D->first_coord().mesh_size(),
                              grid2D->second_coord().mesh_size()),
                          grid2D},
                      mobility_axes2{a_mobility},
                      grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(a_mobility.rows() == grid2D->first_coord().mesh_size());
                    assert(a_mobility.cols() == grid2D->second_coord().mesh_size());
                    assert(medium_compressibility.rows() == grid2D->first_coord().mesh_size());
                    assert(medium_compressibility.cols() == grid2D->second_coord().mesh_size());

                    assert(mobility_axes1.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility_axes1.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes1.cols() == grid2D->second_coord().mesh_size());
                }
            };

            template <typename Grid2D_t>
            struct HeatProps
            {
                HeatProps(
                    const auto &logs,
                    const cptr<Grid2D_t> grid2D)
                    : HeatProps{
                          logs.medium_vol_heatcapacity,
                          logs.medium_heat_conductivity,
                          grid2D}
                {
                }

                HeatProps(
                    const Logs::MediumHeatVolumetricCapacity &medium_vol_heatcapacity,
                    const Logs::HeatConductivity &heat_conductivity,
                    const cptr<Grid2D_t> grid2D)
                    : HeatProps{
                          FieldFactory::create(medium_vol_heatcapacity, grid2D),
                          FieldFactory::create(heat_conductivity, grid2D),
                          grid2D}
                {
                }

                HeatProps(
                    const MediumHeatVolumetricCapacity<Grid2D_t> &a_medium_vol_heatcapacity,
                    const MediumHeatConductivity<Grid2D_t> &a_medium_heat_conductivity,
                    const cptr<Grid2D_t> grid2D)
                    : medium_vol_heatcapacity{a_medium_vol_heatcapacity},
                      medium_heat_conductivity_axes1{a_medium_heat_conductivity},
                      medium_heat_conductivity_axes2{a_medium_heat_conductivity},
                      grid2D{grid2D}
                {
                }

                template <
                    typename Completion_t>
                void apply_well(
                    const Completion_t &completion)
                {
#pragma region SET-HEAT-CAPACITY
                    // first column -- inside the tube, contains only water
                    medium_vol_heatcapacity.col(0ll) =
                        completion.flow().volumetric_heat_capacity() *
                        completion.flow().area() /
                        grid2D->face_area_axes1(0ll);
                    // second column -- from tube inner radius to column outer radius
                    medium_vol_heatcapacity.col(1ll) =
                        completion.casing_volumetric_heat_capacity() *
                        completion.casing_area() /
                        grid2D->face_area_axes1(1ll);
                    // third column -- cement cross-section
                    medium_vol_heatcapacity.col(2ll) =
                        completion.cement_volumetric_heat_capacity();
#pragma endregion
#pragma region SET-HEAT-CONDUCTIVITY
                    // heat conductivity of flowing water in r-direction is infinite
                    this->medium_heat_conductivity_axes2.col(0ll) =
                        std::numeric_limits<RealType>::infinity();
                    // put values for cementOuter at medium_vol_heatcapacity.col(1ll).
                    // CementOuter is a part of col(1ll)
                    //    const auto &grid_r = grid2D->second_coord;
                    const auto &sandface = completion.back();
                    medium_heat_conductivity_axes2.col(2ll) =
                        sandface.heat_conductivity();
                    // r_{1/2} is fixed at HeatFaceProps container

                    // interpolate verticle heat conductivity:
                    // (1) modify water heat conductivity in col(0ll)
                    const auto &flow = completion.front();
                    medium_heat_conductivity_axes1.col(0ll) =
                        flow.heat_conductivity() *
                        flow.area() / grid2D->face_area_axes1(0ll);
                    // (2) set casing heat conductivity in col(1ll)
                    medium_heat_conductivity_axes1.col(1ll) =
                        completion.integral_vertical_casing_heat_conductivity() *
                        completion.casing_area() / grid2D->face_area_axes1(1ll);
                    // (3) set cement heat conductivity in col(2ll)
                    medium_heat_conductivity_axes1.col(2ll) =
                        completion.integral_vertical_cement_heat_conductivity() *
                        completion.cement_area() / grid2D->face_area_axes1(2ll);
#pragma endregion
                }

                MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
                // orthotropic medium
                MediumHeatConductivity<Grid2D_t>
                    medium_heat_conductivity_axes1,
                    medium_heat_conductivity_axes2;
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // Properties

    namespace FaceProperties
    {
        namespace Rocks
        {
            template <typename Grid2D_t>
            struct RocksFaceProps
            {
                RocksFaceProps(
                    const Properties::Rocks::RocksProps<Grid2D_t> &props,
                    const cptr<Grid2D_t> grid2D)
                    : mobility{
                          FaceInterpolatedFieldFactory::create(
                              props.mobility_axes1,
                              props.mobility_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(mobility.face_vals_axes1.rows() == grid2D->first_coord().dual_size()-2ll);
                    assert(mobility.face_vals_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility.face_vals_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility.face_vals_axes2.cols() == grid2D->second_coord().dual_size()-2ll);
                }

                const Mobility<Grid2D_t> mobility;
                const cptr<Grid2D_t> grid2D;
            };

            template <typename Grid2D_t>
            struct HeatFaceProps
            {
                HeatFaceProps(
                    const Properties::Rocks::HeatProps<Grid2D_t> &props,
                    const cptr<Grid2D_t> grid2D)
                    : medium_heat_conductivity{
                          FaceInterpolatedFieldFactory::create(
                              props.medium_heat_conductivity_axes1,
                              props.medium_heat_conductivity_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                }

                template <
                    typename Completion_t>
                void apply_well(
                    const Completion_t &completion)
                {
                    using namespace std;
                    const auto &grid_r{grid2D->second_coord()};
                    const auto r1{completion.radial_node_position()};
                    const auto &grid_z{grid2D->first_coord()};

#pragma region SET-HEAT-CONDUCTIVITY
                    const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(r1)};
                    medium_heat_conductivity.face_vals_axes2.col(0ll) =
                        1 / zeta_0;
                    const auto zeta_02{completion.zeta_02(grid_r.mesh_nodes(2ll))};
                    medium_heat_conductivity.face_vals_axes2.col(1ll) =
                        1 / (zeta_02 - zeta_0);
#pragma endregion
                }

                MediumHeatConductivity<Grid2D_t> medium_heat_conductivity;
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks

    } // FaceProperties
} // GPN