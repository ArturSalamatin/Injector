#pragma once

#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Utils
    {
        struct Utils
        {
            template <typename IsPermeable_t>
            const static auto make_corrected_capacity_term(
                const IsPermeable_t &is_permeable,
                const auto grid2D_rocks)
            {
                return Properties::FieldFactory::create(
                    StepPropertyContainer{1.0 - is_permeable.log_vals},
                    grid2D_rocks);
            }
        };

    } // Utils
} // GPN