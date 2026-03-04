#pragma once

#include <Injector/Grids/Defines.h>

#include <Eigen/Core>

namespace GPN
{    
    namespace EqSolver
    {
        /// @brief A factor that multiplies the time derivative numerical approximation.
        /// It takes into account the capacity factor in the differential equation,
        /// the capacity member of the class,
        /// as well as the cell volumes in the finite volume approximation.
        /// Later the user of the class calls the divide_by_time_step method to 
        /// divide the factor by dt for the particular time step of integration.
        struct TemporalTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                template <typename Capacity_t, typename Grid_t>
                TemporalTerm(
                    const Capacity_t &factor,
                    const Grid_t &grid)
                    : capacity{grid.volumes() * factor.values()} // volumes are taken into account
                {
                    for (auto j{0ll}; j < this->capacity.cols(); ++j)
                        for (auto i{0ll}; i < this->capacity.rows(); ++i)
                        {
                            assert(!std::isinf(this->capacity(i, j)));
                            assert(!std::isnan(this->capacity(i, j)));
                        }
                }

                auto Divide(const RealType tau) const
                {
                    assert(tau > 0.0);
                    return (static_cast<RealType>(1.0) / tau) * capacity;
                }

                void divide_by_time_step(const RealType tau)
                {
                    const_cast<Field_t&>(capacity_by_dt) = Divide(tau);
                }
                
                // multiplied by cell volume
                const Field_t capacity;
                // divided by dt by cell volume
                const Field_t capacity_by_dt;
            };

    } // EqSolver
} // GPN