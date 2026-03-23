#pragma once

#include <cassert>
#include <vector>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/FaceProperties.hpp>
#include <Injector/Properties/JT_FieldFactory.hpp>

#include <Injector/Model/Hydrodynamic/SomeRatesFactory.hpp>

namespace GPN
{
    namespace GasFaceProperties
    {
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct CompressibleGasRatesFactory
            : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
        {
            using Base = FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
            using Base::first_size;
            using Base::fluid;
            using Base::well;
            using Base::get_history_record;
            using Base::get_pressure_field;
            using Base::grid2D_rocks;
            using Base::history;
            using Base::second_size;
            using Base::solution;

            CompressibleGasRatesFactory(
                cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const ptr<Well_t> well,
                const ptr<History_t> history,
                const Fluid_t &fluid,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure)
                : Base{pressure_field, grid2D_rocks, well, history, fluid},
                  kh_factor{
                      set_kh_factor(
                          pressure_field->face_permeability.face_vals_axes2,
                          grid2D_rocks->first_coord().control_volumes)}
            {
                const auto &face_permeability{pressure_field->face_permeability};
                assert(face_permeability.face_vals_axes1.rows() == first_size - 1ll);
                assert(face_permeability.face_vals_axes1.cols() == second_size - Grid2D_t::l_margin);
                assert(face_permeability.face_vals_axes2.rows() == first_size);
                assert(face_permeability.face_vals_axes2.cols() == second_size - Grid2D_t::l_margin - 1ll);

                for (auto col{Grid2D_t::l_margin + 1ll}, count{0ll}; col < second_size; ++col, ++count)
                {
                    for (auto row{0ll}; row < kh_factor.rows(); ++row)
                        assert(!std::isnan(kh_factor(row, count)) && !std::isinf(kh_factor(row, count)));
                }
            }

            /// @brief set the flow field at the next time moment
            /// @param t current time moment
            /// @param t_step step to the next time moment
            /// @param T temperature at the entire computation domain (well+rocks)
            /// @param P pressure at the entire computation domain (well+rocks)
            void set_flow_field(
                double t, RealType t_step, const auto &T, const auto &P)
            {
                const auto &kh{kh_factor};
                const auto &gas{fluid};
                const auto margin{grid2D_rocks->l_margin};
                assert(margin == 3ll);
                const auto sandface_temperature{Base::well->get_sandface_temperature()};

                const auto first_size{this->first_size};
                const auto second_size{this->second_size};

                Base::set_flow_field(
                    t, t_step,
                    // MASS rates setter in collector
                    [&kh, &gas, &T](const ptrdiff_t count, const ptrdiff_t col, const auto &P)
                    {
                        // K = rho/mu
                        // kh = 2*pi*h*k
                        const auto K{gas.K((T.col(col - 1ll) + T.col(col)) / 2, (P.col(col - 1ll) + P.col(col)) / 2)};
                        // const auto out{(kh.col(count) * K * (P.col(col - 1ll) - P.col(col))).eval()};
                        // std::cout << "rate:\n" << out.transpose() <<  std::endl;
                        return (kh.col(count) * K * (P.col(col - 1ll) - P.col(col))).eval();
                    },
                    // sandface_pressure setter in well
                    [&sandface_temperature, this](const auto &record, const auto &collector_pressure)
                    {
                        const auto out{
                            this->well->get_pressure_at_sandface(
                                record,
                                sandface_temperature,
                                collector_pressure)};
                                
                        assert(std::all_of(
                            out.cbegin(),
                            out.cend(),
                            [](const auto &v)
                            {
                                return !std::isnan(v) && !std::isinf(v);
                            }));

                        return out;
                    },
                    // heat_capacity calculator
                    FaceProperties::HeatCapacityMultiplier /*<T1,T2>*/ {
                        [&T, &P, &gas, first_size, second_size]() { // multiier for verticle rates
                            if constexpr (
                                std::is_same_v<
                                    PhasePointProperties::PointGas, std::decay_t<decltype(gas)>>)
                            { // if gat-type == PhasePointProperties::PointGas
                                // then return a const value
                                return gas.specific_heat_capacity(nullptr, nullptr);
                            }
                            else
                            { // otherwise gas properties are T,P-dependent,
                                // calculate the matrix of property value
                                // using namespace Eigen::placeholders;
                                FaceValuesContainer local_T(first_size + 1ll, second_size),
                                local_P(first_size + 1ll, second_size);

                                local_T.row(0ll) = T.row(0ll);
                                local_T.middleRows(1, first_size - 1ll) = (T.topRows(first_size - 1ll) + T.bottomRows(first_size - 1ll)) / 2;
                                local_T.bottomRows<1ll>() = T.bottomRows<1ll>();
                                
                                local_P.row(0ll) = P.row(0ll);
                                local_P.middleRows(1, first_size - 1ll) = (P.topRows(first_size - 1ll) + P.bottomRows(first_size - 1ll)) / 2;
                                local_P.bottomRows<1ll>() = P.bottomRows<1ll>();

                                return gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P});
                            }
                        },
                        [&T, &P, &gas, first_size, second_size]() { // multiier for horizontal rates
                            if constexpr (
                                std::is_same_v<
                                    PhasePointProperties::PointGas, std::decay_t<decltype(gas)>>)
                            { // if gat-type == PhasePointProperties::PointGas
                                // then return a const value
                                return gas.specific_heat_capacity(nullptr, nullptr);
                            }
                            else
                            { // otherwise gas properties are T,P-dependent,
                                // calculate the matrix of property value
                                //using namespace Eigen::placeholders;                                
                                FaceValuesContainer local_T(first_size, second_size + 1ll),
                                local_P(first_size, second_size + 1ll);

                                local_T.col(0ll) = T.col(0ll);
                                local_T.middleCols(1, second_size - 1ll) = (T.leftCols(second_size - 1ll) + T.rightCols(second_size - 1ll)) / 2;
                                local_T.rightCols<1ll>() = T.rightCols<1ll>();
                                
                                local_P.col(0ll) = P.col(0ll);
                                local_P.middleCols(1, second_size - 1ll) = (P.leftCols(second_size - 1ll) + P.rightCols(second_size - 1ll)) / 2;
                                local_P.rightCols<1ll>() = P.rightCols<1ll>();

                                return gas.specific_heat_capacity(FieldTD::T{local_T}, FieldTD::P{local_P});
                            }
                        }});
            }

        protected:
            /// @brief for the gas phase it is just permeability,
            /// multiplied by 2*pi*h
            const FaceValuesContainer kh_factor;

        private:
            static auto set_kh_factor(const auto &permeability, const auto &h)
            {
                const auto pi{std::numbers::pi_v<RealType>};
                return FaceValuesContainer{permeability.colwise() * (h * 2.0 * pi)};
            }
        };
    } // GasFaceProperties
} // GPN
