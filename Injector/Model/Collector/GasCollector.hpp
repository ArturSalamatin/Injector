#pragma once
#include <cassert>
#include <iterator>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Model/Collector/SomeCollector.hpp>

namespace GPN
{
    namespace GasLogs
    {
        namespace Hydrodynamics
        {
            template <typename Grid1D_t>
            using BaseHydrodynamics =
                Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>;

            template <typename Grid1D_t>
            using Hydrodynamics =
                Logs::Hydrodynamics::Hydrodynamics<Grid1D_t,
                                                   GasLogs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>>;
        } // Hydrodynamics
    } // GasLogs

    namespace GasProperties
    {
        namespace Rocks
        {
            template <typename Grid2D_t, typename Base_t /*Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>*/>
            struct GasRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
            {
                using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
                using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;

                GasRocksProps(
                    const Base_t &base_hydrodynamics,
                    const auto &fluid,
                    const cptr<Grid2D_t> grid2D)
                    : Base{base_hydrodynamics, grid2D},
                      permeability_axes2{Properties::FieldFactory::create(base_hydrodynamics.permeability, grid2D)}
                {
                    assert(permeability_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability_axes2.cols() == grid2D->second_coord().mesh_size());
                }

                Properties::Mobility<Grid2D_t>
                    permeability_axes2;
            };

            template <typename Grid2D_t>
            using RocksProps = GasProperties::Rocks::GasRocksProps<Grid2D_t,
                                                                   GasLogs::Hydrodynamics::BaseHydrodynamics<
                                                                       std::decay_t<typename Grid2D_t::Axes1Coordinate_t>>>;
        } // Rocks
    } // GasProperties

    namespace GasFaceProperties
    {
        namespace Rocks
        {
            template <typename Grid2D_t>
            struct RocksFaceProps
            {
                RocksFaceProps(
                    const auto /*Properties::Rocks::BaseRocksProps<Grid2D_t, Base_t>*/ &props,
                    const cptr<Grid2D_t> grid2D)
                    : permeability{
                          FaceProperties::FaceInterpolatedFieldFactory::create(
                              props.mobility_axes1,
                              props.permeability_axes2,
                              grid2D)},
                      grid2D{grid2D}
                {
                    assert(permeability.face_vals_axes1.rows() == grid2D->first_coord().dual_size() - 2ll);
                    assert(permeability.face_vals_axes1.cols() == grid2D->second_coord().mesh_size());
                    assert(permeability.face_vals_axes2.rows() == grid2D->first_coord().mesh_size());
                    assert(permeability.face_vals_axes2.cols() == grid2D->second_coord().dual_size() - 2ll);
                }

                const FaceProperties::Permeability<Grid2D_t> permeability;
                const cptr<Grid2D_t> grid2D;
            };
        } // Rocks
    } // GasFaceProperties
} // GPN