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
            template <typename Grid2D_t>
            using RocksProps = Properties::Rocks::RocksProps<Grid2D_t,
                LiquidLogs::Hydrodynamics::BaseHydrodynamics<
                    std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
            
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
                    const LiquidProperties::Rocks::RocksProps<Grid2D_t> &props,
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