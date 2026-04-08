#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Model/Completion.hpp>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/PhysicalField.hpp>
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

            /// @brief Aggregates logs, relative to the solid core sample (керн).
            /// They are is_permeable, is_perforated, porosity, and permeability.
            /// External pressure log may also be included in this set.
            /// @tparam Grid1D_t Grid in the z-direction.
            template <typename Grid1D_t>
            struct CoreSampleLogs
            {
                CoreSampleLogs(
                    const auto &is_permeable_stencils,
                    const auto &is_perforated_stencils,
                    const auto &porosity_stencils,
                    const auto &permeability_stencils,
                    const auto &ext_pressure_stencils,
                    const Grid1D_t &grid)
                    : is_permeable{IsPermeableFactory::create(is_permeable_stencils, grid)},
                      is_perforated{IsPerforatedFactory::create(is_perforated_stencils, is_permeable_stencils, grid)},
                      permeability{PermeabilityFactory::create(permeability_stencils, is_permeable_stencils, grid)},
                      porosity{PorosityFactory::create(porosity_stencils, is_permeable_stencils, grid)},
                      ext_pressure{ExtPressureFactory::create(
                          ext_pressure_stencils, is_permeable_stencils, grid)},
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
                            ((is_permeable(i) == 0.0) && (is_perforated(i) == 0.0) && (porosity(i) == 0.0) && (permeability(i) == 0.0) && (ext_pressure(i) == 0.0)));
                    }
                }

                const IsPermeable is_permeable;
                const IsPerforated is_perforated;
                const Permeability permeability;
                const Porosity porosity;
                const ExternalPressure ext_pressure;
                const LogValuesContainer is_permeable_stencils;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };

            /// @brief Collector logs required for heat balance simulations
            /// @tparam Grid1D_t grid type in the verticle z-direction
            template <typename Grid1D_t>
            struct HeatSolidLogs
            {
                HeatSolidLogs(const HeatSolidLogs &) noexcept = default;
                HeatSolidLogs(
                    const auto &solid_density,
                    const auto &solid_specific_heatcapacity,
                    const auto &solid_heat_conductivity,
                    const Grid1D_t &grid)
                    : solid_density{
                          SolidDensityFactory::create(solid_density, grid)},
                      solid_specific_heatcapacity{SolidSpecificHeatCapacityFactory::create(solid_specific_heatcapacity, grid)}, solid_heat_conductivity{HeatConductivityFactory::create(solid_heat_conductivity, grid)}, solid_vol_heatcapacity{SolidVolumetricHeatCapacityFactory::create(solid_density, solid_specific_heatcapacity, grid)}, grid{grid}
                {
                    assert(solid_density.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_specific_heatcapacity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(solid_heat_conductivity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);

                    assert(this->solid_density.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_specific_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                    assert(this->solid_vol_heatcapacity.size() == grid.dual_nodes.size() - 1ll);
                }

                const Logs::SolidDensity solid_density;
                const Logs::SolidSpecificHeatCapacity solid_specific_heatcapacity;
                const Logs::HeatConductivity solid_heat_conductivity;
                const Logs::SolidVolumetricHeatCapacity solid_vol_heatcapacity;
                // respective grid in z-direction
                const Grid1D_t &grid;
            };

            /// @brief Collector logs required for heat balance simulations
            /// @tparam Grid1D_t grid type in the verticle z-direction
            template <typename Grid1D_t>
            struct HeatMediumLogs : public HeatSolidLogs<Grid1D_t>
            {
                using Base = HeatSolidLogs<Grid1D_t>;
                HeatMediumLogs(
                    const HeatSolidLogs<Grid1D_t> &core_heat_logs,
                    const Logs::Porosity &porosity,
                    const auto &fluid)
                    : Base{core_heat_logs},
                      medium_heat_conductivity{
                          HeatConductivity{
                              StepPropertyGrid{
                                  StepPropertyContainer{
                                      porosity * fluid.heat_conductivity +
                                      (1.0 - porosity) * Base::solid_heat_conductivity},
                                  Base::grid}}},
                      medium_vol_heatcapacity{
                          MediumHeatVolumetricCapacity{
                              StepPropertyGrid{
                                  StepPropertyContainer{
                                      porosity * fluid.volumetric_heat_capacity +
                                      (1.0 - porosity) * Base::solid_vol_heatcapacity},
                                  Base::grid}}}
                {
                    assert(this->medium_heat_conductivity.size() == Base::grid.dual_nodes.size() - 1ll);
                    assert(this->medium_vol_heatcapacity.size() == Base::grid.dual_nodes.size() - 1ll);
                }
                const HeatConductivity medium_heat_conductivity;
                const MediumHeatVolumetricCapacity medium_vol_heatcapacity;
            };

            template <typename Grid1D_t>
            using HeatLogs = HeatMediumLogs<Grid1D_t>;
        } // Rocks

        namespace Hydrodynamics
        {
            /// @brief This class extends the CoreSampleLogs class with the external pressure log.
            /// @tparam Grid1D_t Grid in the z-direction.
            template <typename Grid1D_t>
            using BaseHydrodynamics = Rocks::CoreSampleLogs<Grid1D_t>;

            /// @brief Extends a set of logs given in Base_t-class with a skin factor log.
            /// @tparam Grid1D_t Grid in the z-direction.
            /// @tparam Base_t Base class. Its set of logs is extended with the skin-factor log.
            template <typename Grid1D_t, typename Base_t>
            struct Hydrodynamics
                : public Base_t /*BaseHydrodynamics<Grid1D_t>*/
            {
                using Base = Base_t /*BaseHydrodynamics<Grid1D_t>*/;
                using Base::is_permeable_stencils;

                Hydrodynamics(
                    const Base &base_hydrodynamics,
                    const auto &skin_stencils)
                    : Base{base_hydrodynamics},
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
            template <typename Grid2D_rocks_t>
            struct CollectorPorosityPermeability
            {
                using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;

                const Properties::Permeability<Grid2D_rocks_t> permeability;
                const Properties::Porosity<Grid2D_rocks_t> porosity;
                const cptr<Grid2D_rocks_t> grid2D;

                CollectorPorosityPermeability(
                    const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const cptr<Grid2D_rocks_t> grid2D)
                    : permeability{
                          FieldFactory::create(
                              core_logs.permeability,
                              grid2D)},
                      porosity{FieldFactory::create(core_logs.porosity, grid2D)}, grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(permeability.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.cols() == grid2D->second_coord().mesh_size());
                }
            };

            template <typename Grid2D_t, typename Base_t>
            struct CommonBaseRocksProps
            {
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                Properties::Mobility<Grid2D_t>
                    mobility_axes1;

                Properties::Porosity<Grid2D_t> porosity;

                const cptr<Grid2D_t> grid2D;

                const Base_t base_hydrodynamics;

                CommonBaseRocksProps(
                    const Base_t &base_hydrodynamics,
                    const cptr<Grid2D_t> grid2D)
                    : base_hydrodynamics{base_hydrodynamics},
                      mobility_axes1{
                          GridNodeValues2D::Zero(
                              grid2D->first_coord().mesh_size(),
                              grid2D->second_coord().mesh_size()),
                          grid2D},
                      porosity{FieldFactory::create(base_hydrodynamics.porosity, grid2D)},
                      grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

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
                          logs.solid_vol_heatcapacity,
                          grid2D}
                {
                }

                HeatProps(
                    const Logs::MediumHeatVolumetricCapacity &medium_vol_heatcapacity,
                    const Logs::HeatConductivity &heat_conductivity,
                    const Logs::SolidVolumetricHeatCapacity &solid_vol_heatcapacity,
                    const cptr<Grid2D_t> grid2D)
                    : HeatProps{
                          FieldFactory::create(medium_vol_heatcapacity, grid2D),
                          FieldFactory::create(heat_conductivity, grid2D),
                          FieldFactory::create(solid_vol_heatcapacity, grid2D),
                          grid2D}
                {
                }

                HeatProps(
                    const MediumHeatVolumetricCapacity<Grid2D_t> &a_medium_vol_heatcapacity,
                    const MediumHeatConductivity<Grid2D_t> &a_medium_heat_conductivity,
                    const SolidHeatVolumetricCapacity<Grid2D_t> &a_solid_vol_heatcapacity,
                    const cptr<Grid2D_t> grid2D)
                    : medium_vol_heatcapacity{a_medium_vol_heatcapacity},
                      medium_heat_conductivity_axes1{a_medium_heat_conductivity},
                      medium_heat_conductivity_axes2{a_medium_heat_conductivity},
                      solid_vol_heatcapacity{a_solid_vol_heatcapacity},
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
#pragma region SET-SOLID-HEAT-CAPACITY
                    // first column -- inside the tube, contains only water
                    solid_vol_heatcapacity.col(0ll) = 0.0;
                    // second column -- from tube inner radius to column outer radius
                    solid_vol_heatcapacity.col(1ll) = medium_vol_heatcapacity.col(1ll);
                    // third column -- cement cross-section
                    solid_vol_heatcapacity.col(2ll) = medium_vol_heatcapacity.col(2ll);
#pragma endregion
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

                Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
                Properties::SolidHeatVolumetricCapacity<Grid2D_t> solid_vol_heatcapacity;
                // orthotropic medium
                Properties::MediumHeatConductivity<Grid2D_t>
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
            template <typename Grid2D_rocks_t>
            struct CollectorFacePermeability
            {
                using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;

                const FaceProperties::Permeability<Grid2D_rocks_t> permeability;
                const cptr<Grid2D_rocks_t> grid2D;

                CollectorFacePermeability(
                    const Properties::Permeability<Grid2D_rocks_t> &
                        permeability,
                    const cptr<Grid2D_rocks_t> grid2D)
                    : permeability{
                          FaceInterpolatedFieldFactory::create(
                              0.0*permeability,
                              permeability,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(grid2D->first_coord().dual_stencils.dual_nodes.size() <=
                           grid2D->first_coord().dual_size());

                    assert(permeability.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.cols() == grid2D->second_coord().mesh_size());

                    auto perm_axes1 = const_cast<FaceProperties::Permeability<Grid2D_rocks_t> &>(this->permeability).face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D->second_coord().volumes().transpose();
                    auto perm_axes2 = const_cast<FaceProperties::Permeability<Grid2D_rocks_t> &>(this->permeability).face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D->first_coord().volumes();
                }
            };

            template <typename Grid2D_t>
            struct HeatFaceProps
            {
                HeatFaceProps(
                    const Properties::Rocks::HeatProps<Grid2D_t> &props,
                    const cptr<Grid2D_t> grid2D)
                    : medium_heat_conductivity{
                          FaceProperties::FaceInterpolatedFieldFactory::create(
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

                FaceProperties::MediumHeatConductivity<Grid2D_t> medium_heat_conductivity;
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // FaceProperties

    template <typename Gas_t, typename Grid2D_Rocks_t>
    struct CollectorDataFactory
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = Gas_t;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/);
    };

    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<GPN::PhasePropertiesJT, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = GPN::PhasePropertiesJT;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::MediumCompressibility &medium_compressibility,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : core_logs{core_logs},
              medium_compressibility{medium_compressibility},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              mobility_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create axes1 mobility = k*mu in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                            //   .rowwise() *
                            //       grid2D_rocks->face_area_axes1.transpose()
                              / gas.viscosity,
                          grid2D_rocks},
                      // create axes2 mobility = k*mu in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                            //  .colwise() *
                            //     grid2D_rocks->face_area_axes2.transpose()
                              / gas.viscosity,
                          grid2D_rocks},
                      grid2D_rocks)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        const auto medium_compressibility_field() const
        {
            return medium_compressibility.log_vals.replicate(1ll, second_coord_size);
        }
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        const auto &laplace_factor() const
        {
            return mobility_area_face;
        }
        const auto &laplace_factor_axes_1() const
        {
            const auto &out{mobility_area_face.face_vals_axes1};
            const auto &axes2_area{grid2D_rocks->second_coord().volumes()};
            const auto &axes1_nodes{grid2D_rocks->first_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) == 0.0 /*axes2_area(col)* permeability_log()(row)/(axes1_nodes(col)-axes1_nodes(col-1ll))*/);
                }
            }

            return mobility_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            const auto &out{mobility_area_face.face_vals_axes2};
            const auto &axes1_area{grid2D_rocks->first_coord().volumes()};
            const auto &axes2_nodes{grid2D_rocks->second_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) ==
                           axes1_area(row) * permeability_log()(row) / fluid.viscosity /
                               std::log(axes2_nodes(col) / axes2_nodes(col - 1ll)));
                }
            }

            return mobility_area_face.face_vals_axes2;
        }
        const auto &fluid() const
        {
            return gas;
        }

        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }
        const auto &ext_pressure_log() const
        {
            return core_logs.ext_pressure;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::MediumCompressibility medium_compressibility;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        FaceProperties::Mobility<Grid2D_Rocks_t> mobility_area_face;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<PhasePointProperties::PointGas, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = PhasePointProperties::PointGas;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : core_logs{core_logs},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              mass_mobility_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create mass mobility = k*rho/mu*S in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                    .rowwise() *
                              grid2D_rocks->second_coord().volumes().transpose() *
                              gas.K(nullptr, nullptr),
                          grid2D_rocks},
                      // create mass mobility = k*rho/mu*S in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size()).colwise() *
                              grid2D_rocks->first_coord().volumes() *
                              gas.K(nullptr, nullptr),
                          grid2D_rocks},
                      grid2D_rocks)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        const RealType medium_compressibility_field() const
        {
            return gas.density.D_DP(nullptr, nullptr);
        }
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        const auto &laplace_factor() const
        {
            return mass_mobility_area_face;
        }
        const auto &laplace_factor_axes_1() const
        {
            const auto &out{mass_mobility_area_face.face_vals_axes1};
            const auto &axes2_area{grid2D_rocks->second_coord().volumes()};
            const auto &axes1_nodes{grid2D_rocks->first_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) == 0.0 /*axes2_area(col)* permeability_log()(row)/(axes1_nodes(col)-axes1_nodes(col-1ll))*/);
                }
            }

            return mass_mobility_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            const auto &out{mass_mobility_area_face.face_vals_axes2};
            const auto &axes1_area{grid2D_rocks->first_coord().volumes()};
            const auto &axes2_nodes{grid2D_rocks->second_coord().mesh_nodes};
            for (auto col{1ll}; col < second_coord_size; ++col)
            {
                for (auto row{1ll}; row < first_coord_size; ++row)
                {
                    assert(out(row, col) ==
                           gas.K(nullptr, nullptr) * axes1_area(row) * permeability_log()(row) /
                               std::log(axes2_nodes(col) / axes2_nodes(col - 1ll)));
                }
            }

            return mass_mobility_area_face.face_vals_axes2;
        }
        const auto &fluid() const
        {
            return gas;
        }

        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        FaceProperties::Mobility<Grid2D_Rocks_t> mass_mobility_area_face;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    template <typename Grid2D_Rocks_t>
    struct CollectorDataFactory<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
    {
        using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
        using fluid_type = PhaseFieldProperties::FieldGas;

        CollectorDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_Rocks_t> grid2D_rocks,
            const GPN::GridNodeValues2D &overall_temperature,
            const GPN::GridNodeValues2D &overall_pressure)
            : core_logs{core_logs},
              gas{gas},
              first_coord_size{grid2D_rocks->first_coord().mesh_size()},
              second_coord_size{grid2D_rocks->second_coord().mesh_size()},
              permeability_area_face{
                  // create permeability in every internal face of the grid
                  FaceProperties::FaceInterpolatedFieldFactory::create(
                      // create permeability in every cell
                      Properties::Field{
                          GPN::GridNodeValues2D::Zero(grid2D_rocks->first_coord().mesh_size(), grid2D_rocks->second_coord().mesh_size())
                                  .rowwise() *
                              grid2D_rocks->face_area_axes1.transpose(),
                          grid2D_rocks},
                      // create permeability in every cell
                      Properties::Field{
                          core_logs.permeability.log_vals.replicate(1ll, grid2D_rocks->second_coord().mesh_size())
                                  .colwise() *
                              grid2D_rocks->face_area_axes2.transpose(),
                          grid2D_rocks},
                      grid2D_rocks)},
              overall_temperature{overall_temperature},
              overall_pressure{overall_pressure},
              collector_temperature{grid2D_rocks->map(overall_temperature)},
              collector_pressure{grid2D_rocks->map(overall_pressure)},
              grid2D_rocks{grid2D_rocks}
        {
        }

        const auto porosity_field() const
        {
            return core_logs.porosity.log_vals.replicate(1ll, second_coord_size);
        }
        const auto &volume_field() const
        {
            return grid2D_rocks.volumes();
        }
        const GridNodeValues2D medium_compressibility_field() const
        {
            return gas.density.D_DP(
                FieldTD::T{collector_temperature},
                FieldTD::P{collector_pressure});
        }
        const auto permeability_field() const
        {
            return core_logs.permeability.log_vals.replicate(1ll, second_coord_size);
        }

        const auto &permeability_face_area_axes1() const
        {
            return permeability_area_face.face_vals_axes1;
        }
        const auto &permeability_face_area_axes2() const
        {
            return permeability_area_face.face_vals_axes2;
        }

        const auto laplace_factor() const
        {
            const FieldTD::T T1{(collector_temperature.topRows(first_coord_size - 1ll) +
                                 collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P1{(collector_pressure.topRows(first_coord_size - 1ll) +
                                 collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                2.0};

            const FieldTD::T T2{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                 collector_temperature.rightCols(second_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P2{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                 collector_pressure.rightCols(second_coord_size - 1ll)) /
                                2.0};

            return FaceProperties::Mobility<Grid2D_Rocks_t>{
                permeability_face_area_axes1() * gas.K(T1, P1),
                permeability_face_area_axes2() * gas.K(T2, P2),
                grid2D_rocks};
        }
        const auto &laplace_factor_axes_1() const
        {
            const FieldTD::T T1{(collector_temperature.topRows(first_coord_size - 1ll) +
                                 collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P1{(collector_pressure.topRows(first_coord_size - 1ll) +
                                 collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                2.0};
            return permeability_face_area_axes1() * gas.K(T1, P1);
        }
        const auto &laplace_factor_axes_2() const
        {
            const FieldTD::T T2{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                 collector_temperature.rightCols(second_coord_size - 1ll)) /
                                2.0};
            const FieldTD::P P2{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                 collector_pressure.rightCols(second_coord_size - 1ll)) /
                                2.0};
            return permeability_face_area_axes2() * gas.K(T2, P2);
        }

        const auto &fluid() const
        {
            return gas;
        }

        const auto &permeability_log() const
        {
            return core_logs.permeability;
        }
        const auto &porosity_log() const
        {
            return core_logs.porosity;
        }
        const auto &is_permeable_log() const
        {
            return core_logs.is_permeable;
        }

    protected:
        const ptrdiff_t first_coord_size, second_coord_size;
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> core_logs;
        FaceProperties::Permeability<Grid2D_Rocks_t> permeability_area_face;
        const GPN::GridNodeValues2D &overall_temperature;
        const GPN::GridNodeValues2D &overall_pressure;
        const cMapGridNodeValues2D collector_temperature;
        const cMapGridNodeValues2D collector_pressure;
        const fluid_type &gas;
        const cptr<Grid2D_Rocks_t> grid2D_rocks;
    };

    template <typename Grid2D_t>
    struct BaseCollectorHeatDataFactory
    {
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

        template <typename Completion_t>
        BaseCollectorHeatDataFactory(
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
            : core_logs{core_logs},
              core_heat_logs{core_heat_logs},
              grid2D{grid2D},
              porosity{make_porosity_field(core_logs, grid2D), grid2D},
              solid_vol_heatcapacity{make_solid_vol_heatcapacity(core_heat_logs, completion, grid2D), grid2D},
              solid_heat_conductivity_axes1{make_solid_heat_conductivity_axes1(core_heat_logs, completion, grid2D), grid2D},
              solid_heat_conductivity_axes2{make_solid_heat_conductivity_axes2(core_heat_logs, completion, grid2D), grid2D},
              flow{completion.flow()}
        {
        }

        
        const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs;
        const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs;
        const Properties::Porosity<Grid2D_t> porosity;
        const Properties::SolidHeatVolumetricCapacity<Grid2D_t> solid_vol_heatcapacity;

        const Properties::SolidHeatConductivity<Grid2D_t>
            solid_heat_conductivity_axes1, solid_heat_conductivity_axes2;

        const cptr<Grid2D_t> grid2D;

        const auto &porosity_field() const
        {
            return porosity;
        }
        const auto &volume_field() const
        {
            return grid2D->volumes();
        }
        const auto &solid_vol_heatcapacity_field() const
        {
            return solid_vol_heatcapacity;
        }
#pragma region MAKE-METHODS
    protected:
        const GPN::Completion::ExtrudedRing &flow;
        const GridNodeValues2D static make_porosity_field(
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_porosity{
                core_logs.porosity.log_vals.replicate(1ll, grid2D->second_coord().mesh_size())};
            a_porosity.col(0ll) = 1.0;
            a_porosity.col(1ll) = 0.0;
            a_porosity.col(2ll) = 0.0;
            return a_porosity;
        }

        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_vol_heatcapacity(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_vol_heatcapacity{
                core_heat_logs.solid_vol_heatcapacity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // first column -- flow in the tube
            // do nothing
            // second column -- from tube inner radius to column outer radius
            a_solid_vol_heatcapacity.col(1ll) =
                completion.casing_volumetric_heat_capacity() *
                completion.casing_area() /
                grid2D->face_area_axes1(1ll);
            // third column -- cement cross-section
            a_solid_vol_heatcapacity.col(2ll) =
                completion.cement_volumetric_heat_capacity();
            return a_solid_vol_heatcapacity;
        }

        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_heat_conductivity_axes1(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_heat_conductivity{
                core_heat_logs.solid_heat_conductivity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // // interpolate verticle heat conductivity:
            // // (1) modify water heat conductivity in col(0ll)
            // const auto &flow = completion.front();
            // medium_heat_conductivity_axes1.col(0ll) =
            //     flow.heat_conductivity() *
            //     flow.area() / grid2D->face_area_axes1(0ll);
            // (2) set casing heat conductivity in col(1ll)
            a_solid_heat_conductivity.col(1ll) =
                completion.integral_vertical_casing_heat_conductivity() *
                completion.casing_area() / grid2D->face_area_axes1(1ll);
            // (3) set cement heat conductivity in col(2ll)
            a_solid_heat_conductivity.col(2ll) =
                completion.integral_vertical_cement_heat_conductivity() *
                completion.cement_area() / grid2D->face_area_axes1(2ll);
            return a_solid_heat_conductivity;
        }

        template <
            typename Completion_t>
        const GridNodeValues2D static make_solid_heat_conductivity_axes2(
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_solid_heat_conductivity{
                core_heat_logs.solid_heat_conductivity.log_vals
                    .replicate(1ll, grid2D->second_coord().mesh_size())};
            // solid heat conductivity in the zero column, inside the cell
            // is not used. So, does not change it at all
            // a_solid_heat_conductivity.col(0ll) = 1.0;
            // put values for cementOuter at medium_vol_heatcapacity.col(1ll).
            // CementOuter is a part of col(1ll)
            //    const auto &grid_r = grid2D->second_coord;
            const auto &sandface = completion.back();
            a_solid_heat_conductivity.col(2ll) =
                sandface.heat_conductivity();
            return a_solid_heat_conductivity;
        }
#pragma endregion
    };

    /// @brief Approximate values of serached-for field at cell faces
    /// with axes2 as face normal
    struct FaceValueAxes2
    {
        FaceValueAxes2() noexcept = default;
        FaceValueAxes2(const FaceValueAxes2 &) noexcept = default;
        FaceValueAxes2(FaceValueAxes2 &&) noexcept = default;

    protected:
        static auto face_value(const auto &field)
        {
            const ptrdiff_t size{field.cols() - 1ll};
            return ((field.leftCols(size) + field.rightCols(size)) / 2.0).eval();
        }
        static auto multiplier(
            const auto &face_heat_conductivity,
            const auto &face_area)
        {
            return face_heat_conductivity.array().colwise() * face_area.array();
        }
    };

    /// @brief Approximate values of serached-for field at cell faces
    /// with axes1 as face normal
    struct FaceValueAxes1
    {
        FaceValueAxes1() noexcept = default;
        FaceValueAxes1(const FaceValueAxes1 &) noexcept = default;
        FaceValueAxes1(FaceValueAxes1 &&) noexcept = default;

    protected:
        static auto face_value(const auto &field)
        {
            const ptrdiff_t size{field.rows() - 1ll};
            return ((field.topRows(size) + field.bottomRows(size)) / 2.0).eval();
        }

        static auto multiplier(
            const auto &face_heat_conductivity,
            const auto &face_area)
        {
            return face_heat_conductivity.array().rowwise() * face_area.transpose().array();
        }
    };

    template <typename Gas_t, typename Grid2D_t>
    struct CollectorHeatDataFactory
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = Gas_t;

        template <typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              gas{gas},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(gas, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(gas, completion, grid2D),
                      grid2D)}
        {
            const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(completion.radial_node_position())};
            heat_conductivity_area_face.face_vals_axes2.col(0ll) =
                grid2D->face_area_axes2.transpose() / zeta_0;
            const auto zeta_02{completion.zeta_02(grid2D->second_coord().mesh_nodes(2ll))};
            heat_conductivity_area_face.face_vals_axes2.col(1ll) =
                grid2D->face_area_axes2.transpose() / (zeta_02 - zeta_0);
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() *
                    grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() *
                    grid2D->face_area_axes2.transpose();

            return FaceProperties::FaceInterpolatedFieldFactory::create(
                Properties::Field{axes1, grid2D},
                Properties::Field{axes2, grid2D},
                grid2D);
        }

        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        const auto &fluid() const
        {
            return gas;
        }

        const GridNodeValues2D heatcapacity_field(const auto &T, const auto &P) const
        {
            return (this->porosity_field().values() * make_fluid_heat_capacity(FieldTD::T{T}, FieldTD::P{P})
                    + (1.0 - this->porosity_field().values()) * this->solid_vol_heatcapacity_field().values())
                   * Base::volume_field();
        }

    protected:
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        const ptrdiff_t first_coord_size, second_coord_size;
        FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        const fluid_type &gas;

#pragma region MAKE-METHODS
        const GridNodeValues2D make_fluid_heat_capacity(
            const FieldTD::T &T, const FieldTD::P &P) const
        {
            GridNodeValues2D a_fluid_heat_capacity{
                gas.volumetric_heat_capacity(T, P)};
            a_fluid_heat_capacity.col(0ll) *=
                Base::flow.area() / Base::grid2D->face_area_axes1(0ll);
            return a_fluid_heat_capacity;
        }

        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            const auto &flow = completion.front();
            a_fluid_heat_conductivity.col(0ll) =
                gas.heat_conductivity *
                flow.area() / grid2D->face_area_axes1(0ll);
            return a_fluid_heat_conductivity;
        }

        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            a_fluid_heat_conductivity.col(0ll) =
                std::numeric_limits<RealType>::infinity();
            return a_fluid_heat_conductivity;
        }
#pragma endregion
    };

    template <typename Grid2D_t>
    struct CollectorHeatDataFactory<PhasePointProperties::PointGas, Grid2D_t>
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = PhasePointProperties::PointGas;

        template <
            typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &gas,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              gas{gas},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              fluid_vol_heatcapacity{make_fluid_vol_heatcapacity(gas, completion, grid2D), grid2D},
              medium_vol_heatcapacity{
                  make_medium_vol_heatcapacity(
                      gas, completion,
                      this->porosity_field().values(),
                      this->solid_vol_heatcapacity_field().values(), grid2D),
                  grid2D},
              //   fluid_heat_conductivity_axes1{make_fluid_heat_conductivity_axes1(gas, completion, grid2D), grid2D},
              //   fluid_heat_conductivity_axes2{make_fluid_heat_conductivity_axes2(gas, completion, grid2D), grid2D},
              //   medium_heat_conductivity_axes1{
              //       Base::porosity() * Base::solid_heat_conductivity_axes_1() +
              //           (1.0 - Base::porosity()) * make_fluid_heat_conductivity_axes1(gas, completion, grid2D),
              //       grid2D},
              //   medium_heat_conductivity_axes2{
              //       Base::porosity() * Base::solid_heat_conductivity_axes_2() +
              //           (1.0 - Base::porosity()) * make_fluid_heat_conductivity_axes2(gas, completion, grid2D),
              //       grid2D},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(gas, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(gas, completion, grid2D),
                      grid2D)}
        {
            const Eigen::ArrayX<RealType> zeta_0{completion.zeta_0(completion.radial_node_position())};
            heat_conductivity_area_face.face_vals_axes2.col(0ll) =
                grid2D->face_area_axes2.transpose() / zeta_0;
            const auto zeta_02{completion.zeta_02(grid2D->second_coord().mesh_nodes(2ll))};
            heat_conductivity_area_face.face_vals_axes2.col(1ll) =
                grid2D->face_area_axes2.transpose() / (zeta_02 - zeta_0);
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() *
                    grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() *
                    grid2D->face_area_axes2.transpose();

            return FaceProperties::FaceInterpolatedFieldFactory::create(
                // create heat_conductivity_axes1*S in every cell
                Properties::Field{
                    axes1, grid2D},
                // create heat_conductivity_axes2*S in every cell
                Properties::Field{
                    axes2, grid2D},
                grid2D);
        }

        const auto &fluid_vol_heatcapacity_field() const
        {
            return fluid_vol_heatcapacity.values();
        }
        const auto &medium_vol_heatcapacity_field() const
        {
            return medium_vol_heatcapacity.values();
        }
        const auto heatcapacity_field() const
        {
            return medium_vol_heatcapacity_field() * Base::volume_field();
        }

        const auto heatcapacity_field(
            [[maybe_unused]] const auto & /*T*/,
            [[maybe_unused]] const auto & /*P*/) const
        {
            return heatcapacity_field();
        }

        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        const auto &fluid() const
        {
            return gas;
        }

    protected:
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        const ptrdiff_t first_coord_size, second_coord_size;
        const Properties::FluidHeatVolumetricCapacity<Grid2D_t> fluid_vol_heatcapacity;
        const Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
        // const Properties::FluidHeatConductivity<Grid2D_t>
        //     fluid_heat_conductivity_axes1, fluid_heat_conductivity_axes2;
        // const Properties::MediumHeatConductivity<Grid2D_t>
        //     medium_heat_conductivity_axes1, medium_heat_conductivity_axes2;

        FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        const fluid_type &gas;

#pragma region MAKE-METHODS
        template <
            typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            // // interpolate verticle heat conductivity:
            // // (1) modify fluid heat conductivity in col(0ll)
            const auto &flow = completion.front();
            a_fluid_heat_conductivity.col(0ll) =
                gas.heat_conductivity *
                flow.area() / grid2D->face_area_axes1(0ll);
            return a_fluid_heat_conductivity;
        }

        template <
            typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_heat_conductivity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.heat_conductivity)};
            // resistivity to heat transfer is negligible in radial direction
            // in the flowing fluid inside the well
            a_fluid_heat_conductivity.col(0ll) =
                std::numeric_limits<RealType>::infinity();

            return a_fluid_heat_conductivity;
        }

        template <
            typename Completion_t>
        static const GridNodeValues2D make_fluid_vol_heatcapacity(
            const fluid_type &gas,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_vol_heatcapacity{
                GridNodeValues2D::Constant(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size(),
                    gas.volumetric_heat_capacity(nullptr, nullptr))};
            // first column -- inside the tube, contains only water
            a_fluid_vol_heatcapacity.col(0ll) =
                a_fluid_vol_heatcapacity.col(0ll) *
                completion.flow().area() /
                grid2D->face_area_axes1(0ll);
            return a_fluid_vol_heatcapacity;
        }

        template <
            typename Completion_t>
        static GridNodeValues2D make_medium_vol_heatcapacity(
            const fluid_type &gas,
            const Completion_t &completion,
            const auto &porosity_field,
            const auto &solid_vol_heatcapacity_field,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a_fluid_vol_heatcapacity{
                make_fluid_vol_heatcapacity(
                    gas, completion, grid2D)};

            return (1.0 - porosity_field) * solid_vol_heatcapacity_field +
                   porosity_field * a_fluid_vol_heatcapacity;
        }
#pragma endregion
    };

    template <typename Grid2D_t>
    struct CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>
        : public BaseCollectorHeatDataFactory<Grid2D_t>
    {
        using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
        using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
        using fluid_type = PhasePropertiesJT;

        template <typename Completion_t>
        CollectorHeatDataFactory(
            const fluid_type &fluid,
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
            const Logs::Rocks::HeatSolidLogs<Grid1D_t> &core_heat_logs,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_temperature*/,
            [[maybe_unused]] const GPN::GridNodeValues2D & /*overall_pressure*/)
            : Base{core_logs, core_heat_logs, completion, grid2D},
              fluid_ref{fluid},
              first_coord_size{grid2D->first_coord().mesh_size()},
              second_coord_size{grid2D->second_coord().mesh_size()},
              fluid_vol_heatcapacity{make_fluid_vol_heatcapacity(fluid, completion, grid2D), grid2D},
              medium_vol_heatcapacity{
                  make_medium_vol_heatcapacity(
                      fluid, completion,
                      this->porosity_field().values(),
                      this->solid_vol_heatcapacity_field().values(), grid2D),
                  grid2D},
              heat_conductivity_area_face{
                  make_medium_heat_conductivity_area_face(
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes1.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes1(fluid, completion, grid2D),
                      (1.0 - this->porosity_field().values()) * this->solid_heat_conductivity_axes2.values() +
                          this->porosity_field().values() * make_fluid_heat_conductivity_axes2(fluid, completion, grid2D),
                      grid2D)}
        {
        }

        const auto static make_medium_heat_conductivity_area_face(
            GridNodeValues2D axes1,
            GridNodeValues2D axes2,
            const cptr<Grid2D_t> grid2D)
        {
            axes1 = axes1.rowwise() * grid2D->face_area_axes1.transpose();
            axes2 = axes2.colwise() * grid2D->face_area_axes2.transpose();
            return FaceProperties::FaceInterpolatedFieldFactory::create(
                Properties::Field{axes1, grid2D},
                Properties::Field{axes2, grid2D},
                grid2D);
        }

        const auto &fluid_vol_heatcapacity_field() const
        {
            return fluid_vol_heatcapacity.values();
        }
        const auto &medium_vol_heatcapacity_field() const
        {
            return medium_vol_heatcapacity.values();
        }
        const auto heatcapacity_field() const
        {
            return medium_vol_heatcapacity_field() * Base::volume_field();
        }
        const auto heatcapacity_field(
            [[maybe_unused]] const auto & /*T*/,
            [[maybe_unused]] const auto & /*P*/) const
        {
            return heatcapacity_field();
        }

        const auto &laplace_factor() const
        {
            return heat_conductivity_area_face;
        }

        template <typename Direction_t>
        const auto directed_laplace_factor() const
        {
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes1>)
                return laplace_factor_axes_1();
            if constexpr (std::is_same_v<Direction_t, FaceValueAxes2>)
                return laplace_factor_axes_2();
        }

        const auto &fluid() const { return fluid_ref; }

    protected:
        const auto &laplace_factor_axes_1() const
        {
            assert(heat_conductivity_area_face.face_vals_axes1.rows() == Base::grid2D->first_coord().mesh_size() - 1ll);
            assert(heat_conductivity_area_face.face_vals_axes1.cols() == Base::grid2D->second_coord().mesh_size());
            return heat_conductivity_area_face.face_vals_axes1;
        }
        const auto &laplace_factor_axes_2() const
        {
            assert(heat_conductivity_area_face.face_vals_axes2.rows() == Base::grid2D->first_coord().mesh_size());
            assert(heat_conductivity_area_face.face_vals_axes2.cols() == Base::grid2D->second_coord().mesh_size() - 1ll);
            return heat_conductivity_area_face.face_vals_axes2;
        }

        const ptrdiff_t first_coord_size, second_coord_size;
        const Properties::FluidHeatVolumetricCapacity<Grid2D_t> fluid_vol_heatcapacity;
        const Properties::MediumHeatVolumetricCapacity<Grid2D_t> medium_vol_heatcapacity;
        const FaceProperties::HeatConductivity<Grid2D_t> heat_conductivity_area_face;
        const fluid_type &fluid_ref;

#pragma region MAKE-METHODS
        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes1(
            const fluid_type &fluid,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.heat_conductivity)};
            const auto &flow = completion.front();
            a.col(0ll) = fluid.heat_conductivity * flow.area() / grid2D->face_area_axes1(0ll);
            return a;
        }

        template <typename Completion_t>
        const GridNodeValues2D static make_fluid_heat_conductivity_axes2(
            const fluid_type &fluid,
            [[maybe_unused]] const Completion_t & /*completion*/,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.heat_conductivity)};
            a.col(0ll) = std::numeric_limits<RealType>::infinity();
            return a;
        }

        template <typename Completion_t>
        static const GridNodeValues2D make_fluid_vol_heatcapacity(
            const fluid_type &fluid,
            const Completion_t &completion,
            const cptr<Grid2D_t> grid2D)
        {
            GridNodeValues2D a{GridNodeValues2D::Constant(
                grid2D->first_coord().mesh_size(),
                grid2D->second_coord().mesh_size(),
                fluid.volumetric_heat_capacity)};
            a.col(0ll) = a.col(0ll) * completion.flow().area() / grid2D->face_area_axes1(0ll);
            return a;
        }

        template <typename Completion_t>
        static GridNodeValues2D make_medium_vol_heatcapacity(
            const fluid_type &fluid,
            const Completion_t &completion,
            const auto &porosity_field,
            const auto &solid_vol_heatcapacity_field,
            const cptr<Grid2D_t> grid2D)
        {
            return (1.0 - porosity_field) * solid_vol_heatcapacity_field +
                   porosity_field * make_fluid_vol_heatcapacity(fluid, completion, grid2D);
        }
#pragma endregion
    };
} // GPN