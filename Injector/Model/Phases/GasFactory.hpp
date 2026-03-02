#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

namespace GPN
{
    namespace GasPhase
    {
        struct GasPointFactory
        {
            static auto create(
                const PhasePointProperties::Viscosity& viscosity,
                const PhasePointProperties::Density& density,
                const PhasePointProperties::SpecificHeatCapacity& specific_heat_capacity)
            {
                return PhasePointProperties::PointGas{
                    viscosity,
                    density,
                    specific_heat_capacity
                };
            }
        };

        struct GasFieldFactory{
        
            static auto create(
                const PhaseFieldProperties::Viscosity& viscosity,
                const PhaseFieldProperties::Density& density,
                const PhaseFieldProperties::SpecificHeatCapacity& specific_heat_capacity)
            {
                return PhaseFieldProperties::FieldGas{
                    viscosity,
                    density,
                    specific_heat_capacity
                };
            }
        };

        struct TableLinearPropertyFactory
        {
            TableLinearPropertyFactory(
                const auto t_min, const auto t_max,
                const auto p_min, const auto p_max,
                const auto a, const auto b, const auto c)
                : a{a}, b{b}, c{c},
                  t_min{t_min}, t_max{t_max},
                  p_min{p_min}, p_max{p_max}
            {
            }

            PhaseFieldProperties::SomePhaseTableProperty
            create_linear(const auto t_size, const auto p_size)
            {
                using namespace GPN;
                Eigen::ArrayX<RealType> T(t_size + 1ll), P(p_size + 1ll);
                const RealType t_step{(t_max - t_min) / t_size},
                    p_step{(p_max - p_min) / p_size};
                for (auto row{0ll}; row < T.rows(); ++row)
                    T(row) = t_min + t_step * row;
                for (auto row{0ll}; row < P.rows(); ++row)
                    P(row) = p_min + p_step * row;

                Eigen::ArrayXX<RealType> table(T.rows(), P.rows());
                for (auto col{0ll}; col < P.rows(); ++col)
                    for (auto row{0ll}; row < T.rows(); ++row)
                    {
                        table(row, col) = (*this)(T(row), P(col));
                    }
                return {ColumnTD::T{T}, ColumnTD::P{P}, table};
            }

            const GPN::RealType operator()(const RealType T, const RealType P)
            {
                return c * (1 - T / a - P / b);
            }
            const GPN::RealType D_DT(const RealType T, const RealType P)
            {
                return -c / a;
            }
            const GPN::RealType D_DP(const RealType T, const RealType P)
            {
                return -c / b;
            }

            const GPN::RealType a, b, c, t_min, t_max, p_min, p_max;
        };

    } // GasPhase
} // GPN
