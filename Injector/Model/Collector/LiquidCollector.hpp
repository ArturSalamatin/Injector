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
    namespace Logs
    {
        namespace LiquidHydrodynamics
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
            using Hydrodynamics = 
                Hydrodynamics::Hydrodynamics<Grid1D_t,
                    LiquidHydrodynamics::BaseHydrodynamics<Grid1D_t>>;        
        } // LiquidHydrodynamics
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
                    const Logs::LiquidHydrodynamics::BaseHydrodynamics<Grid1D_t> &base_hydrodynamics,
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

                const Logs::LiquidHydrodynamics::BaseHydrodynamics<Grid1D_t> base_hydrodynamics;
 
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