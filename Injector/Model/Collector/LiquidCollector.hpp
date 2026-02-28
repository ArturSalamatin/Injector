#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

namespace GPN
{
    namespace LiquidLogs
    {
        namespace Hydrodynamics
        {
            /// @brief Extend the @Hydrodynamics::BaseHydrodynamics<Grid1D_t> set of logs 
            /// with medium_compressibility log.
            /// @tparam Grid1D_t Grid in the z-direction.
            template<typename Grid1D_t>
            struct BaseHydrodynamics
                : public Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>
            {
                using Base = Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>;
                using Base::is_permeable;
                using Base::grid;

                BaseHydrodynamics(
                    const Logs::Rocks::CoreSampleLogs<Grid1D_t> &core_logs,
                    const auto &medium_compressibility_stencils,
                    const auto &ext_pressure_stencils)
                    : Base{core_logs, ext_pressure_stencils},
                      medium_compressibility{Logs::MediumCompressibilityFactory::create(
                          medium_compressibility_stencils, core_logs.is_permeable_stencils, core_logs.grid)}
                {
                    assert(medium_compressibility_stencils.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                    assert(medium_compressibility.size() == grid.dual_nodes.size() - 1ll);
                    for (auto i{0ll}; i < is_permeable.size(); ++i)
                    {
                        assert(
                            (is_permeable(i) == 1.0) ||
                            ((is_permeable(i) == 0.0) && (medium_compressibility(i) == 0.0)));
                    }
                }

                const Logs::MediumCompressibility medium_compressibility;
            };
        
            // template<typename Grid1D_t>
            // using Hydrodynamics = 
            //     Logs::Hydrodynamics::Hydrodynamics<Grid1D_t,
            //         LiquidLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>>;        
        } // LiquidHydrodynamics
    } // Logs

    namespace LiquidProperties
    {
        namespace Rocks
        {
            template <typename Grid2D_t, typename Base_t /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/>
            struct LiquidRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
            {
                using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                LiquidRocksProps(
                    const Base_t &base_hydrodynamics,
                    const PhaseProperties &fluid,
                    const cptr<Grid2D_t> grid2D)
                                    : Base{base_hydrodynamics, grid2D},
                      medium_compressibility{Properties::FieldFactory::create(base_hydrodynamics.medium_compressibility, grid2D)},
                      mobility_axes2{Properties::FieldFactory::create(base_hydrodynamics.permeability / fluid.viscosity, grid2D)}
                {
                    assert(medium_compressibility.rows() == grid2D->first_coord().mesh_size());
                    assert(medium_compressibility.cols() == grid2D->second_coord().mesh_size());
                    assert(mobility_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(mobility_axes2.cols() == grid2D->second_coord().mesh_size());
                }

                Properties::MediumCompressibility<Grid2D_t> 
                    medium_compressibility;                
                Properties::Mobility<Grid2D_t>
                    mobility_axes2;
            };

            template <typename Grid2D_t>
            using RocksProps = LiquidProperties::Rocks::LiquidRocksProps<Grid2D_t,
                LiquidLogs::Hydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
            
        } // Rocks
    } // Properties

    namespace FaceProperties
    {
        namespace Rocks
        {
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