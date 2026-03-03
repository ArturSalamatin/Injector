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
            typename Density_t>
        struct BaseGas
        {
            BaseGas(const Viscosity_t &viscosity_table,
                const Density_t &density_table)
                : viscosity{viscosity_table},
                  density{density_table}
            {
            }

            const Viscosity_t viscosity;
            const Density_t density;
        };

        template <
            typename Viscosity_t,
            typename Density_t,
            typename K_t>
        struct Gas : public BaseGas<Viscosity_t, Density_t>
        {
            using Base = BaseGas<Viscosity_t, Density_t>;
            Gas(const Viscosity_t &viscosity_table,
                const Density_t &density_table)
                : Base{viscosity_table, density_table},
                K{K_t{Base::viscosity, Base::density}}
            {
            }

            const K_t K;
        };
    } // Phases

    namespace PhasePointProperties
    {
        struct SomePhasePointProperty : public PointTD::TDProperty
        {
            using PointTD::TDProperty::TDProperty;

            RealType operator()(const auto /*t*/, const auto /*PointTD::P p*/) const
            {
                return SomePhasePointProperty::val;
            }

            RealType D_DT(const auto /*PointTD::T*/, const auto /*PointTD::P*/) const
            {
                return 0.0;
            }
            RealType D_DP(const auto /*PointTD::T*/, const auto /*PointTD::P*/) const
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
            K(const Viscosity &viscosity,
                const Density &density)
                : SomePhasePointProperty{density/viscosity}
            {
            }
        };

        using PointGas = Phases::Gas<Viscosity, Density, K>;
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

                assert(t_step > 0.0);
                for (auto row{1ll}; row < T.rows() - 1ll; ++row)
                    assert(std::abs(T(row + 1ll) - T(row) - t_step) < 1E-12 * t_step);

                assert(p_step > 0.0);
                for (auto row{1ll}; row < P.rows() - 1ll; ++row)
                    assert(std::abs(P(row + 1ll) - P(row) - p_step) < 1E-12 * p_step);
            }

            SomePhaseTableProperty(const SomePhaseTableProperty &) = default;
            SomePhaseTableProperty(SomePhaseTableProperty &&) = default;

            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return bilinear_interpolator(t, p);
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
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                return P_diff(t, p);
            }

        protected:
            const MeshNodesContainer T, P;
            const GridNodeValues2D table_values;

            const RealType t_step, p_step, cell_area;

        private:
            const RealType bilinear_interpolator(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                assert(T_l <= t);
                assert(T_r >= t);
                assert(P_l <= p);
                assert(P_r >= p);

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
                    std::min(T.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                assert(T_l <= t);
                assert(T_r >= t);
                assert(P_l <= p);
                assert(P_r >= p);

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
                    std::min(T.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 1ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};

                assert(T_l <= t);
                assert(T_r >= t);
                assert(P_l <= p);
                assert(P_r >= p);

                return (
                           -table_values(t_r_id, p_l_id) * (t - T_l) -
                           table_values(t_l_id, p_l_id) * (T_r - t) +
                           table_values(t_r_id, p_r_id) * (t - T_l) +
                           table_values(t_l_id, p_r_id) * (T_r - t)) /
                       cell_area;
            }
        };

        struct SomeRatioOfPhaseTableProperty
        {
            SomeRatioOfPhaseTableProperty(
                const SomePhaseTableProperty &top,
                const SomePhaseTableProperty &bottom)
                : top{top}, bottom{bottom}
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
                            top(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col))) /
                            bottom(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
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

        protected:
            const SomePhaseTableProperty &top;
            const SomePhaseTableProperty &bottom;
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
        struct HeatCapacity : public SomePhaseTableProperty
        {
            HeatCapacity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            HeatCapacity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        struct ThermalConductivity : public SomePhaseTableProperty
        {
            ThermalConductivity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            ThermalConductivity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
    
        struct K : public SomeRatioOfPhaseTableProperty
        {
            K(const Viscosity &viscosity,
                const Density &density)
                : SomeRatioOfPhaseTableProperty{density, viscosity}
            {
            }

        };
    
        using FieldGas = Phases::Gas<Viscosity, Density, K>;
    
    } // PhaseFieldProperties

} // GPN