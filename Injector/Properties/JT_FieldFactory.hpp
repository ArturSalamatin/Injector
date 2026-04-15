#pragma once

#include <cassert>
#include <utility>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Properties
    {
        struct JT_FieldFactory
        {
            static auto create_spatial(
                const auto &rates_factory)
            {
                const auto &overall_temperature{rates_factory.pressure_field->current_temperature()};
                const auto &overall_pressure{rates_factory.pressure_field->current_pressure()};

                const auto /*not &*/ grid2D_ptr{rates_factory.grid2D};
                const auto first_coord_size{
                    grid2D_ptr->first_coord().mesh_size()};
                const auto second_coord_size{
                    grid2D_ptr->second_coord().mesh_size()};
                GridNodeValues2D values{
                    GridNodeValues2D::Zero(
                        first_coord_size,
                        second_coord_size)};

                const auto &flux2_pos{rates_factory.get_heat_flow_in_axes2_pos()};
                const auto &flux2_neg{rates_factory.get_heat_flow_in_axes2_neg()};
                const auto &is_permeable{rates_factory.pressure_field->is_permeable};
                const auto &pressure{rates_factory.get_pressure_field()};

                assert(flux2_pos.cols() == flux2_neg.cols());
                assert(flux2_pos.cols() == second_coord_size + 1ll);

                // row-array
                MeshNodesContainerT buffer{MeshNodesContainer::Zero(second_coord_size)};
                for (auto row{0ll}; row < first_coord_size; ++row)
                {
                    if (is_permeable(row) == 1.0)
                    {
                        buffer =
                            (flux2_pos.row(row).head(second_coord_size) -
                             flux2_neg.row(row).tail(second_coord_size)) *
                            pressure.row(row);

                        buffer.head(second_coord_size - 1ll) +=
                            flux2_neg.block(row, 1ll, 1ll, second_coord_size - 1ll) *
                            pressure.row(row).tail(second_coord_size - 1ll);
                        buffer.tail(second_coord_size - 1ll) -=
                            flux2_pos.block(row, 1ll, 1ll, second_coord_size - 1ll) *
                            pressure.row(row).head(second_coord_size - 1ll);

                        const auto JT{rates_factory.fluid.JT(overall_temperature.row(row), overall_pressure.row(row))};
                        values.row(row) = buffer * JT;
                    }
                }
                // temporal contribution of JT
                // inside the cement is assumed zero
                values.leftCols(rates_factory.grid2D_rocks->l_margin - 1ll) = 0.0;
                // but the cement temperature may be affected by the incoming flux from collector

                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));

                return JT_SpatialComponent{std::move(values), grid2D_ptr};
            }

            static auto create_temporal(
                const auto &rates_factory)
            {
                const auto &overall_temperature{rates_factory.pressure_field->current_temperature()};
                const auto &overall_pressure{rates_factory.pressure_field->current_pressure()};
                const auto adiabatic_factor{rates_factory.fluid.adiabatic_factor(overall_temperature, overall_pressure)};

                const auto &p_field{*(rates_factory.pressure_field)};
                const auto &porosity{p_field.porosity.log_vals};

                const auto /*not &*/ grid2D_ptr{rates_factory.grid2D};
                const auto first_coord_size{
                    grid2D_ptr->first_coord().mesh_size()};
                const auto second_coord_size{
                    grid2D_ptr->second_coord().mesh_size()};
                GridNodeValues2D values{
                    p_field.delta_pressure() * ((grid2D_ptr->volumes() * adiabatic_factor).array().colwise() * porosity)};

                // temporal contribution of JT
                // inside the sandface is assumed zero
                values.leftCols(rates_factory.grid2D_rocks->l_margin) = 0.0;

                for (auto row{0ll}; row < values.rows(); ++row)
                    for (auto col{0ll}; col < values.cols(); ++col)
                        assert(!std::isnan(values(row, col)) && !std::isinf(values(row, col)));

                return JT_SpatialComponent{std::move(values), grid2D_ptr};
            }
        };
    } // Properties
} // GPN