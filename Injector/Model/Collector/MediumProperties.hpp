#pragma once

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

namespace GPN
{
    namespace LogProperties
    {
        struct LogProperties
        {
            template <typename Grid1D_t>
            LogProperties(
                const auto &is_permeable_stencils,
                const auto &is_perforated_stencils,
                const auto &porosity_stencils,
                const auto &permeability_stencils,
                const auto &ext_pressure_stencils,
                const Grid1D_t &grid1D)
                : is_permeable{Logs::IsPermeableFactory::create(is_permeable_stencils, grid1D)},
                  is_perforated{Logs::IsPerforatedFactory::create(is_perforated_stencils, is_permeable_stencils, grid1D)},
                  permeability{Logs::PermeabilityFactory::create(permeability_stencils, is_permeable_stencils, grid1D)},
                  porosity{Logs::PorosityFactory::create(porosity_stencils, is_permeable_stencils, grid1D)},
                  ext_pressure{Logs::ExtPressureFactory::create(
                      ext_pressure_stencils, is_permeable_stencils, grid1D)}
            {
                assert(is_permeable_stencils.size() == grid1D.dual_stencils.dual_nodes.size() - 1ll);
                assert(porosity_stencils.size() == grid1D.dual_stencils.dual_nodes.size() - 1ll);
                assert(permeability_stencils.size() == grid1D.dual_stencils.dual_nodes.size() - 1ll);

                assert(is_permeable.size() == grid1D.dual_nodes.size() - 1ll);
                assert(permeability.size() == grid1D.dual_nodes.size() - 1ll);
                assert(porosity.size() == grid1D.dual_nodes.size() - 1ll);

                for (auto i{0ll}; i < is_permeable.size(); ++i)
                {
                    assert(
                        (is_permeable(i) == 1.0) ||
                        ((is_permeable(i) == 0.0) && (is_perforated(i) == 0.0) && (porosity(i) == 0.0) && (permeability(i) == 0.0) && (ext_pressure(i) == 0.0)));
                }
            }
            const Logs::IsPermeable is_permeable;
            const Logs::IsPerforated is_perforated;
            const Logs::Permeability permeability;
            const Logs::Porosity porosity;
            const Logs::ExternalPressure ext_pressure;
        };
    } // LogProperties
    namespace MediumProperties
    {
        template <typename Fluid_t, typename Grid2D_Rocks_t>
        struct MediumProperties;

        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhasePointProperties::PointGas, Grid2D_Rocks_t>
        {
            MediumProperties(
                const LogProperties::LogProperties &log_properties,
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
            const LogProperties::LogProperties log_properties;
            FaceProperties::Permeability<Grid2D_Rocks_t> permeability;
            FaceProperties::Mobility<Grid2D_Rocks_t> mass_mobility;
            const PhasePointProperties::PointGas &field_gas;

            const Grid2D_Rocks_t &grid2D_rocks;
        };

        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
        {
            MediumProperties(
                const LogProperties::LogProperties &log_properties,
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
            const LogProperties::LogProperties log_properties;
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