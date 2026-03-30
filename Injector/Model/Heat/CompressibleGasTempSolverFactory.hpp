#pragma once

#include <memory>
#include <cassert>
#include <type_traits>

#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    struct CompressibleGasTempSolverFactory
    {
        template <typename CollectorHeatDataFactory_t>
        struct Capacity
        {
            /// @brief
            /// @param porosity porosity of every cell, 2D ArrayXX
            /// @param gas concrete fluid that flows in layers and well
            /// @param temperature temperature of every grid cell, 2D ArrayXX, outside the sandface
            /// @param init_P pressure of every grid cell, 2D ArrayXX, outside the sandface
            /// @param is_permeable log-vector indicator of permeable layers
            /// @param volumes volumes of grid cells, 2D ArrayXX
            Capacity(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : // solid_heat_capacity{(1.0 - porosity.array()) * volumes.array() * solid_vol_heat_capacity.array()},
                  collector_heat_data_factory{collector_heat_data_factory},
                  //  gas{collector_heat_data_factory.gas},
                  temperature{temperature},
                  pressure{pressure}
            {
                assert(temperature.rows() == pressure.rows());
                assert(temperature.cols() == pressure.cols());
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Capacity(Capacity &&) noexcept = default;
            Capacity(const Capacity &) = delete;

            /// @brief generates the "energy" value:
            /// T*V*(m*rho*heat_capacity + (1-m)*rho*heat_capacity)
            /// for the given fields of T (argument) and P (set in ctor)
            /// @param T current (guess) temperature field — not used, coefficients frozen at T_n, P_{n+1}
            const GridNodeValues2D operator()([[maybe_unused]] const auto &T) const
            {
                return collector_heat_data_factory.heatcapacity_field(temperature, pressure);
            }

            /// @brief generates the "energy" value:
            /// T*V*(m*rho*heat_capacity + (1-m)*rho*heat_capacity)
            /// for the initial fields of T (argument) and P (set in ctor)
            const GridNodeValues2D init_capacity() const
            {
                return operator()(temperature);
            }

        protected:
            //    const Gas_t &gas;
            const CollectorHeatDataFactory_t &collector_heat_data_factory;
            // the stationary temperature field,
            // initial temperature - to the start of integration step
            const GridNodeValues2D &temperature;
            // pressure field at the start of integration step
            const GridNodeValues2D &pressure;
        };

        /// @brief Approximate values of serached-for field at cell faces
        /// with axes2 as face normal
        using FaceValueAxes2 = GPN::FaceValueAxes2;

        /// @brief Approximate values of serached-for field at cell faces
        /// with axes1 as face normal
        using FaceValueAxes1 = GPN::FaceValueAxes1;

        template <typename FaceValueAxes_t, typename CollectorHeatDataFactory_t>
        struct SomeLaplace : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            SomeLaplace(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  collector_heat_data_factory{collector_heat_data_factory},
                  face_P{Base::face_value(pressure)},
                  face_T{Base::face_value(temperature)}
            {
                // assert(face_P.rows() == face_heat_conductivity.rows());
                // assert(face_P.cols() == face_heat_conductivity.cols());
                // assert(face_T.rows() == face_heat_conductivity.rows());
                // assert(face_T.cols() == face_heat_conductivity.cols());
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            SomeLaplace(SomeLaplace &&) noexcept = default;
            SomeLaplace(const SomeLaplace &) = default;

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const FaceValuesContainer operator()([[maybe_unused]] const auto &T) const
            {
                return collector_heat_data_factory.directed_laplace_factor<Base>();
            }

            // /// @brief generates the product D_conductivity/D_T == 0 for gas phase
            // /// for the given fields of T and P
            // const FaceValuesContainer D_DT(const auto &T) const
            // {
            //     const FieldTD::T face_T{Base::face_value(T)};
            //     assert(face_T.rows() == face_P.rows());
            //     assert(face_T.cols() == face_P.cols());
            //     return FaceValuesContainer::Zero(face_heat_conductivity.rows(), face_heat_conductivity.cols());
            // }

            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_T;
            //    const Gas_t &gas;

        private:
            const CollectorHeatDataFactory_t &collector_heat_data_factory;

            // const FaceValuesContainer &init_diffusion_impl(const auto &face_T) const
            // {
            //     assert(face_T.rows() == face_P.rows());
            //     assert(face_T.cols() == face_P.cols());
            //     return face_heat_conductivity;
            // }
        };

        template <typename CollectorHeatDataFactory_t>
        struct Laplace
        {
            using LaplaceAxes1 = SomeLaplace<FaceValueAxes1, CollectorHeatDataFactory_t>;
            using LaplaceAxes2 = SomeLaplace<FaceValueAxes2, CollectorHeatDataFactory_t>;

            LaplaceAxes1 laplace_axes1;
            LaplaceAxes2 laplace_axes2;

            Laplace(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : laplace_axes1{
                      collector_heat_data_factory,
                      temperature, pressure},
                  laplace_axes2{
                      collector_heat_data_factory,
                      temperature, pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;
        };

        template <typename FaceValueAxes_t, typename RatesFactory_t>
        struct SomeConvection : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            struct ConvectionFieldPair
            {
                ConvectionFieldPair(auto &pos, auto &neg)
                    : pos{pos}, neg{neg}
                {
                }
                FaceValuesContainer pos;
                FaceValuesContainer neg;
            };

            SomeConvection(
                const cptr<RatesFactory_t> rates_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  rates_factory{rates_factory},
                  face_P{Base::face_value(pressure)},
                  face_T{Base::face_value(temperature)}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            SomeConvection(SomeConvection &&) noexcept = default;
            SomeConvection(const SomeConvection &) = default;

            /// @brief generates the product mass_flux*capacity
            /// for T (argument) and the given field P
            const ConvectionFieldPair operator()(const auto &T) const
            {
                return init_convection_impl(Base::face_value(T));
            }

            /// @brief generates the product mass_q*capacity
            /// for the given fields of T and P
            const ConvectionFieldPair init_convection() const
            {
                return init_convection_impl(face_T);
            }

            const FaceValuesContainer &face_heat_flux_pos() const
            {
                if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes1>)
                {
                    return rates_factory->get_heat_flow_in_axes1_pos();
                }
                else if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes2>)
                {
                    return rates_factory->get_heat_flow_in_axes2_pos();
                }
                else
                {
                    static_assert(false, "Wrong type in SomeConvection::face_heat_flux_pos");
                }
            }
            const FaceValuesContainer &face_heat_flux_neg() const
            {
                if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes1>)
                {
                    return rates_factory->get_heat_flow_in_axes1_neg();
                }
                else if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes2>)
                {
                    return rates_factory->get_heat_flow_in_axes2_neg();
                }
                else
                {
                    static_assert(false, "Wrong type in SomeConvection::face_heat_flux_neg");
                }
            }
            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_T;

        private:
            const cptr<RatesFactory_t> rates_factory;
            const ConvectionFieldPair init_convection_impl(const auto &face_T) const
            {
                return ConvectionFieldPair{
                    face_heat_flux_pos(),
                    face_heat_flux_neg()};
            }
        };

        template <typename RatesFactory_t>
        struct Convection
        {
            using ConvectionAxes1 = SomeConvection<FaceValueAxes1, RatesFactory_t>;
            using ConvectionAxes2 = SomeConvection<FaceValueAxes2, RatesFactory_t>;

            const ConvectionAxes1 convection_axes1;
            const ConvectionAxes2 convection_axes2;

            Convection(
                const cptr<RatesFactory_t> rates_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : convection_axes1{
                      rates_factory,
                      temperature, pressure},
                  convection_axes2{
                      rates_factory,
                      temperature, pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Convection(Convection &&) noexcept = default;
            Convection(const Convection &) = default;
        };

        template <typename FlowFactory_t>
        struct JT
        {
            JT(const cptr<FlowFactory_t> rates_factory,
               const ptrdiff_t rows, const ptrdiff_t cols)
                : rates_factory{rates_factory},
                  _values{GridNodeValues2D::Zero(rows, cols)} {}

            void init(const RealType tau)
            {
                _values = (rates_factory->get_spatial_JT_contribution().array()
                         + rates_factory->get_temporal_JT_contribution().array() / tau)
                              .matrix();
            }

            const GridNodeValues2D &values() const { return _values; }

        private:
            const cptr<FlowFactory_t> rates_factory;
            GridNodeValues2D _values;
        };

        template <
            typename Gas_t,
            typename TemperatureField_t,
            typename FluidRatesFactory_t,
            typename CollectorHeatDataFactory_t,
            typename BC_t,
            typename Grid2D_t>
        static auto create_solver_ptr(
            const Gas_t &gas,
            const TemperatureField_t /*Heat::TemperatureField*/ &temperature_field,
            const FluidRatesFactory_t & /*GasFaceProperties::CompressibleGasRatesFactory*/
                rates_factory,
            const CollectorHeatDataFactory_t &collector_heat_data_factory,
            const BC_t &bc,
            const RealType cur_time,
            const cptr<Grid2D_t> grid2D)
        {
            using Solver_t = typename TemperatureField_t::Solver_t;
            using JT_t = typename TemperatureField_t::JT_t;

            const auto &temperature{temperature_field.get_temperature()};
            const auto &pressure{temperature_field.get_pressure()};
            const ptrdiff_t rows{temperature.rows()};
            const ptrdiff_t cols{temperature.cols()};

            JT_t jt_factor = [&]() -> JT_t {
                if constexpr (std::is_same_v<JT_t, GPN::EqSolver::EmptyJT>)
                    return JT_t{rows, cols};
                else
                    return JT_t{rates_factory, rows, cols};
            }();

            return std::make_unique<Solver_t>(
                Capacity{
                    collector_heat_data_factory,
                    temperature,
                    pressure},
                Laplace{
                    collector_heat_data_factory,
                    temperature,
                    pressure},
                Convection{
                    rates_factory,
                    temperature,
                    pressure},
                std::move(jt_factor),
                grid2D,
                temperature,
                bc, cur_time);
        }
    };
} // GPN