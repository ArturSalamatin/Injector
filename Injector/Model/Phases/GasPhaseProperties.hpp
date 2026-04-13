#pragma once

#include <cassert>
#include <algorithm>
#include <cmath>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>

namespace GPN
{
    namespace Phases
    {
        template <
            typename Viscosity_t,
            typename Density_t,
            typename SpecificHeatCapacity_t,
            typename HeatConductivity_t>
        struct BaseGas
        {
            BaseGas(const Viscosity_t &viscosity_table,
                    const Density_t &density_table,
                    const SpecificHeatCapacity_t &specific_heat_capacity_table,
                    const HeatConductivity_t heat_conductivity)
                : viscosity{viscosity_table},
                  density{density_table},
                  specific_heat_capacity{specific_heat_capacity_table},
                  heat_conductivity{heat_conductivity}
            {
            }

            const Density_t density;
            const Viscosity_t viscosity;
            const SpecificHeatCapacity_t specific_heat_capacity;

            const HeatConductivity_t heat_conductivity;
        };

        template <
            typename Viscosity_t,
            typename Density_t,
            typename K_t,
            typename VolumeticHeatCapacity_t,
            typename SpecificHeatCapacity_t,
            typename JouleThomson_t,
            typename AdiabaticFactor_t,
            typename HeatConductivity_t>
        struct Gas : public BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>
        {
            using Base = BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>;
            Gas(const Viscosity_t &viscosity_table,
                const Density_t &density_table,
                const SpecificHeatCapacity_t &specific_heat_capacity_table,
                const JouleThomson_t &joule_thomson,
                const AdiabaticFactor_t &adiabatic_factor,
                const HeatConductivity_t &heat_conductivity)
                : Base{viscosity_table, density_table, specific_heat_capacity_table, heat_conductivity},
                  K{K_t{Base::density, Base::viscosity}},
                  volumetric_heat_capacity{
                      VolumeticHeatCapacity_t{
                          Base::density,
                          Base::specific_heat_capacity}},
                  JT{joule_thomson},
                  adiabatic_factor{adiabatic_factor}
            {
            }

            const K_t K;
            const VolumeticHeatCapacity_t volumetric_heat_capacity;
            const JouleThomson_t JT;
            const AdiabaticFactor_t adiabatic_factor;
        };
    } // Phases

    namespace PhasePointProperties
    {
        struct SomePhasePointProperty : public PointTD::TDProperty
        {
            using PointTD::TDProperty::TDProperty;

            RealType operator()(
                [[maybe_unused]] const auto & /*PointTD::T t*/,
                [[maybe_unused]] const auto & /*PointTD::P p*/) const
            {
                return SomePhasePointProperty::val;
            }

            RealType D_DT(
                [[maybe_unused]] const auto /*PointTD::T*/,
                [[maybe_unused]] const auto /*PointTD::P*/) const
            {
                return 0.0;
            }
            RealType D_DP(
                [[maybe_unused]] const auto /*PointTD::T*/,
                [[maybe_unused]] const auto /*PointTD::P*/) const
            {
                return 0.0;
            }
        };

        struct Viscosity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        struct Density : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        struct K : public SomePhasePointProperty
        {
            K(
                const Density &density,
                const Viscosity &viscosity)
                : SomePhasePointProperty{density / viscosity}
            {
            }
        };
        struct SpecificHeatCapacity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        struct VolumetricHeatCapacity : public SomePhasePointProperty
        {
            VolumetricHeatCapacity(
                const Density &density,
                const SpecificHeatCapacity &specific_heat_capacity)
                : SomePhasePointProperty{density * specific_heat_capacity}
            {
            }
        };
        struct JouleThomson : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        struct AdiabaticFactor : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        
        struct HeatConductivity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };

        using PointGas = Phases::Gas<
            Viscosity, Density, K, 
            VolumetricHeatCapacity, 
            SpecificHeatCapacity,
            JouleThomson,
            AdiabaticFactor,
            HeatConductivity>;
    } // PhasePointProperties

    namespace PhaseFieldProperties
    {
        struct SomePhaseTableProperty
        {
            SomePhaseTableProperty(
                const ColumnTD::T &T, const ColumnTD::P &P,
                const auto &table_values)
                : T{T}, P{P}, table_values{table_values},
                  t_step{T(1ll) - T(0ll)},
                  p_step{P(1ll) - P(0ll)},
                  cell_area{(T(1ll) - T(0ll)) * (P(1ll) - P(0ll))}
            {
                assert(table_values.rows() == T.rows());
                assert(table_values.cols() == P.rows());

                // verify step uniformity
                assert(t_step > 0.0);
                for (auto row{1ll}; row < T.rows() - 1ll; ++row)
                    assert(std::abs(T(row + 1ll) - T(row) - t_step) < 1E-10 * t_step);

                // verify step uniformity
                assert(p_step > 0.0);
                for (auto row{1ll}; row < P.rows() - 1ll; ++row)
                    assert(std::abs(P(row + 1ll) - P(row) - p_step) < 1E-10 * p_step);
            }

            SomePhaseTableProperty(const SomePhaseTableProperty &) = default;
            SomePhaseTableProperty(SomePhaseTableProperty &&) = default;

            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return bilinear_interpolator(t, p);
            }

            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                // std::cout << "T:\n" << (GridNodeValues2D)t << std::endl;
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            (*this)(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                return T_diff(t, p);
            }
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            T_diff(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                return P_diff(t, p);
            }
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            P_diff(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            operator const GridNodeValues2D &() const
            {
                return table_values.array();
            }

        protected:
            const MeshNodesContainer T, P;
            const GridNodeValues2D table_values;

            const RealType t_step, p_step, cell_area;

        private:
            const RealType bilinear_interpolator(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                // assert(T_l <= t);
                // assert(T_r >= t);
                // assert(P_l <= p);
                // assert(P_r >= p);

                return (
                           table_values(t_r_id, p_l_id) * (P_r - p) * (t - T_l) +
                           table_values(t_l_id, p_l_id) * (P_r - p) * (T_r - t) +
                           table_values(t_r_id, p_r_id) * (p - P_l) * (t - T_l) +
                           table_values(t_l_id, p_r_id) * (p - P_l) * (T_r - t)) /
                       cell_area;
            }
            const RealType T_diff(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                // assert(T_l <= t);
                // assert(T_r >= t);
                // assert(P_l <= p);
                // assert(P_r >= p);

                return (
                           table_values(t_r_id, p_l_id) * (P_r - p) -
                           table_values(t_l_id, p_l_id) * (P_r - p) +
                           table_values(t_r_id, p_r_id) * (p - P_l) -
                           table_values(t_l_id, p_r_id) * (p - P_l)) /
                       cell_area;
            }
            const RealType P_diff(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                // assert(T_l <= t);
                // assert(T_r >= t);
                // assert(P_l <= p);
                // assert(P_r >= p);

                return (
                           -table_values(t_r_id, p_l_id) * (t - T_l) -
                           table_values(t_l_id, p_l_id) * (T_r - t) +
                           table_values(t_r_id, p_r_id) * (t - T_l) +
                           table_values(t_l_id, p_r_id) * (T_r - t)) /
                       cell_area;
            }
        };

        template <
            typename Top_t,
            typename Bottom_t>
        struct SomeRatioOfPhaseTableProperty
        {
            SomeRatioOfPhaseTableProperty(
                const Top_t &top,
                const Bottom_t &bottom)
                : top{top}, bottom{bottom}
            {
            }

            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return top(t, p) / bottom(t, p);
            }
            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                const auto temp{bottom(t, p)};
                return (top.D_DT(t, p) - top(t, p) * bottom.D_DT(t, p) / temp) / temp;
            }
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                const auto temp{bottom(t, p)};
                return (top.D_DP(t, p) - top(t, p) * bottom.D_DP(t, p) / temp) / temp;
            }

            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                return GridNodeValues2D{
                    top(t, p) /
                    bottom(t, p)};
            }
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                const GridNodeValues2D temp{bottom(t, p)};
                return GridNodeValues2D{(top.D_DT(t, p) - top(t, p) * bottom.D_DT(t, p) / temp) / temp};
            }
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                const GridNodeValues2D temp{bottom(t, p)};
                return GridNodeValues2D{(top.D_DP(t, p) - top(t, p) * bottom.D_DP(t, p) / temp) / temp};
            }

        protected:
            const Top_t &top;
            const Bottom_t &bottom;
        };

        template <
            typename Left_t,
            typename Right_t>
        struct SomeProductOfPhaseTableProperty
        {
            SomeProductOfPhaseTableProperty(
                const Left_t &left,
                const Right_t &right)
                : left{left}, right{right}
            {
            }

            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            left(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col))) *
                            right(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return left(t, p) * right(t, p);
            }

            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                return left.D_DT(t, p) * right(t, p) + left(t, p) * right.D_DT(t, p);
            }
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                return left.D_DP(t, p) * right(t, p) + left(t, p) * right.D_DP(t, p);
            }
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                return GridNodeValues2D{left.D_DT(t, p) * right(t, p) + left(t, p) * right.D_DT(t, p)};
            }
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                return GridNodeValues2D{left.D_DP(t, p) * right(t, p) + left(t, p) * right.D_DP(t, p)};
            }

        protected:
            const Left_t &left;
            const Right_t &right;
        };

        struct Viscosity : public SomePhaseTableProperty
        {
            Viscosity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            Viscosity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };

        struct Density : public SomePhaseTableProperty
        {
            Density(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            Density(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        struct JouleThomson : public SomePhaseTableProperty
        {
            JouleThomson(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            JouleThomson(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        struct AdiabaticFactor : public SomePhaseTableProperty
        {
            AdiabaticFactor(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            AdiabaticFactor(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        struct SpecificHeatCapacity : public SomePhaseTableProperty
        {
            SpecificHeatCapacity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            SpecificHeatCapacity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        struct HeatConductivity : public SomePhaseTableProperty
        {
            HeatConductivity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            HeatConductivity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };

        struct K
            : public SomeRatioOfPhaseTableProperty<
                  Density, Viscosity>
        {
            K(
                const Density &density,
                const Viscosity &viscosity)
                : SomeRatioOfPhaseTableProperty{density, viscosity}
            {
            }
        };
        struct VolumetricHeatcapacity
            : public SomeProductOfPhaseTableProperty<
                  Density, SpecificHeatCapacity>
        {
            VolumetricHeatcapacity(
                const Density &density,
                const SpecificHeatCapacity &specific_heat_capacity)
                : SomeProductOfPhaseTableProperty{density, specific_heat_capacity}
            {
            }
        };

        using FieldGas = Phases::Gas<
            Viscosity, Density, K, 
            VolumetricHeatcapacity, 
            SpecificHeatCapacity,
            JouleThomson,
            AdiabaticFactor,
            PhasePointProperties::HeatConductivity>;

    } // PhaseFieldProperties

    // template<typename Gas_t>
    // struct T_type;
    // template<typename Gas_t>
    // struct P_type;

    // template<>
    // struct T_type<PhasePointProperties::PointGas>
    // {
    //     using T = PointTD::T;
    // };
    // template<>
    // struct T_type<PhaseFieldProperties::FieldGas>
    // {
    //     using T = FieldTD::T;
    // };
    // template<>
    // struct P_type<PhasePointProperties::PointGas>
    // {
    //     using P = PointTD::P;
    // };
    // template<>
    // struct P_type<PhaseFieldProperties::FieldGas>
    // {
    //     using P = FieldTD::P;
    // };

    // template<typename Gas_t>
    // using T_t = T_type<Gas_t>::T;
    // template<typename Gas_t>
    // using P_t = P_type<Gas_t>::P;

} // GPN