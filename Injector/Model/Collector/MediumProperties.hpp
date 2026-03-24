#pragma once

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

namespace GPN
{
    namespace MediumProperties
    {
        template <typename Fluid_t, typename Grid2D_Rocks_t>
        struct MediumProperties;

        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhasePointProperties::PointGas, Grid2D_Rocks_t>
        {
            using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
            MediumProperties(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties,
                const PhasePointProperties::PointGas &point_gas,
                const cptr<Grid2D_Rocks_t> &grid2D_rocks,
                const GPN::GridNodeValues2D & /*overall_temperature*/,
                const GPN::GridNodeValues2D & /*overall_pressure*/)
                : field_gas{field_gas},
                  log_properties{log_properties},
                  grid2D_rocks{*grid2D_rocks},
                  first_coord_size{grid2D_rocks->first_coord().mesh_size()},
                  second_coord_size{grid2D_rocks->second_coord().mesh_size()},

                  permeability{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability,
                              grid2D_rocks),
                          grid2D_rocks)},
                  mass_mobility{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability * point_gas.K(nullptr, nullptr),
                              grid2D_rocks),
                          grid2D_rocks)}
            {
                {
                    auto &perm_axes1 = this->permeability.face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                    auto &perm_axes2 = this->permeability.face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
                }
                {
                    auto &perm_axes1 = this->mass_mobility.face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                    auto &perm_axes2 = this->mass_mobility.face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
                }
            }

            const RealType medium_compressibility_field() const
            {
                return field_gas.density.D_DP(nullptr, nullptr);
            }
            const auto porosity_field() const
            {
                return log_properties.porosity.log_vals.replicate(1ll, second_coord_size);
            }
            const auto &volumes() const
            {
                return grid2D_rocks.volumes();
            }
            const auto permeability_field() const
            {
                return log_properties.permeability.log_vals.replicate(1ll, second_coord_size);
            }
            const auto &permeability_face_area_axes1() const
            {
                return permeability.face_vals_axes1;
            }
            const auto &permeability_face_area_axes2() const
            {
                return permeability.face_vals_axes2;
            }

            const auto &laplace_factor_axes_1() const
            {
                return mass_mobility.face_vals_axes1;
            }
            const auto &laplace_factor_axes_2() const
            {
                return mass_mobility.face_vals_axes2;
            }

        protected:
            const ptrdiff_t first_coord_size, second_coord_size;
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties;
            FaceProperties::Permeability<Grid2D_Rocks_t> permeability;
            FaceProperties::Mobility<Grid2D_Rocks_t> mass_mobility;
            const PhasePointProperties::PointGas &field_gas;

            const Grid2D_Rocks_t &grid2D_rocks;
        };

        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
        {
            using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
            MediumProperties(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties,
                const PhaseFieldProperties::FieldGas &field_gas,
                const cptr<Grid2D_Rocks_t> &grid2D_rocks,
                const GPN::GridNodeValues2D &overall_temperature,
                const GPN::GridNodeValues2D &overall_pressure)
                : field_gas{field_gas},
                  log_properties{log_properties},
                  grid2D_rocks{*grid2D_rocks},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure},
                  collector_temperature{grid2D_rocks->map(overall_temperature)},
                  collector_pressure{grid2D_rocks->map(overall_pressure)},
                  first_coord_size{grid2D_rocks->first_coord().mesh_size()},
                  second_coord_size{grid2D_rocks->second_coord().mesh_size()},

                  permeability{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability,
                              grid2D_rocks),
                          grid2D_rocks)}
            {
                auto perm_axes1 = const_cast<FaceProperties::Permeability<Grid2D_Rocks_t> &>(this->permeability).face_vals_axes1;
                perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                auto perm_axes2 = const_cast<FaceProperties::Permeability<Grid2D_Rocks_t> &>(this->permeability).face_vals_axes2;
                perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
            }

            const GridNodeValues2D medium_compressibility_field() const
            {
                return field_gas.density.D_DP(
                    FieldTD::T{collector_temperature},
                    FieldTD::P{collector_pressure});
            }
            const auto porosity_field() const
            {
                return log_properties.porosity.log_vals.replicate(1ll, second_coord_size);
            }
            const auto &volumes() const
            {
                return grid2D_rocks.volumes();
            }
            const auto permeability_field() const
            {
                return log_properties.permeability.log_vals.replicate(1ll, second_coord_size);
            }
            const auto &permeability_face_area_axes1() const
            {
                return permeability.face_vals_axes1;
            }
            const auto &permeability_face_area_axes2() const
            {
                return permeability.face_vals_axes2;
            }

            const auto laplace_factor_axes_1() const
            {
                const FieldTD::T T{(collector_temperature.topRows(first_coord_size - 1ll) +
                                    collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                   2.0};
                const FieldTD::P P{(collector_pressure.topRows(first_coord_size - 1ll) +
                                    collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                   2.0};
                return FaceValuesContainer{permeability_face_area_axes1() * field_gas.K(T, P)};
            }
            const auto laplace_factor_axes_2() const
            {
                const FieldTD::T T{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                    collector_temperature.rightCols(second_coord_size - 1ll)) /
                                   2.0};
                const FieldTD::P P{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                    collector_pressure.rightCols(second_coord_size - 1ll)) /
                                   2.0};
                return FaceValuesContainer{permeability_face_area_axes2() * field_gas.K(T, P)};
            }

        protected:
            const ptrdiff_t first_coord_size, second_coord_size;
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties;
            const FaceProperties::Permeability<Grid2D_Rocks_t> permeability;
            const PhaseFieldProperties::FieldGas &field_gas;

            const GridNodeValues2D &overall_temperature;
            const GridNodeValues2D &overall_pressure;
            const cMapGridNodeValues2D collector_temperature;
            const cMapGridNodeValues2D collector_pressure;
            const Grid2D_Rocks_t &grid2D_rocks;
        };

    } // MediumProperties

} // GPN