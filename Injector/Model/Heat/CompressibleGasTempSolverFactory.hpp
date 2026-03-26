#pragma once

#include <memory>
#include <cassert>
#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>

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
            /// @param T current (guess) temperature field
            const GridNodeValues2D operator()([[maybe_unused]] const auto &T) const
            {
                return collector_heat_data_factory.heatcapacity_field().values();
            }

            /// @brief generates the "energy" value:
            /// T*V*(m*rho*heat_capacity + (1-m)*rho*heat_capacity)
            /// for the initial fields of T (argument) and P (set in ctor)
            const GridNodeValues2D init_capacity() const
            {
                return operator()(temperature);
            }

            // /// @brief generates dE/dT, i.e., the product V*m*D(T*volumetric_heat_capacity)/D_T
            // /// for the given fields of T (argument) and P (set in ctor)
            // const GridNodeValues2D D_DT(const auto &T) const
            // {
            //     assert(T.rows() == P.rows());
            //     assert(T.cols() == P.cols());
            //     return pore_volume.array() * (T.array() * gas.volumetric_heat_capacity.D_DT(T, P) +
            //                                   gas.volumetric_heat_capacity.(T, P));
            // }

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
        using FaceValueAxes2 = GPN::FaceValueAxes1;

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

            std::unique_ptr<LaplaceAxes1> laplace_axes1;
            std::unique_ptr<LaplaceAxes2> laplace_axes2;

            Laplace(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : laplace_axes1{std::make_unique<LaplaceAxes1>(
                      collector_heat_data_factory,
                      temperature, pressure)},
                  laplace_axes2{std::make_unique<LaplaceAxes2>(
                      collector_heat_data_factory,
                      temperature, pressure)}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;
        };

        template <typename FaceValueAxes_t>
        struct SomeConvection : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            struct ConvectionFieldPair
            {
                ConvectionFieldPair(const auto &pos, const auto &neg)
                    : pos{pos}, neg{neg}
                {
                }
                const FaceValuesContainer &pos;
                const FaceValuesContainer &neg;
            };

            SomeConvection(
                const auto &face_heat_flux_pos,
                const auto &face_heat_flux_neg,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  face_heat_flux_pos{face_heat_flux_pos},
                  face_heat_flux_neg{face_heat_flux_neg},
                  face_P{Base::face_value(pressure)},
                  face_T{Base::face_value(temperature)}
            {
                assert(face_heat_flux_neg.rows() == face_heat_flux_pos.rows());
                assert(face_heat_flux_neg.cols() == face_heat_flux_pos.cols());
                if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes1>)
                {
                    assert(face_P.rows() + 2ll == face_heat_flux_pos.rows());
                    assert(face_P.cols() == face_heat_flux_pos.cols());
                    assert(face_T.rows() + 2ll == face_heat_flux_pos.rows());
                    assert(face_T.cols() == face_heat_flux_pos.cols());
                }
                else if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes2>)
                {
                    assert(face_P.rows() == face_heat_flux_pos.rows());
                    assert(face_P.cols() + 2ll == face_heat_flux_pos.cols());
                    assert(face_T.rows() == face_heat_flux_pos.rows());
                    assert(face_T.cols() + 2ll == face_heat_flux_pos.cols());
                }
                else
                {
                    static_assert(false, "Wrong type in SomeConvection::SomeConvection");
                }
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

            /// @brief generates the product mass_q*D_specific_heat_capacity/D_T
            /// for the given fields of T and P
            // const ConvectionFieldPair D_DT(const auto &T) const
            // {
            //     const FieldTD::T face_T{Base::face_value(T)};
            //     assert(face_T.rows() == face_P.rows());
            //     assert(face_T.cols() == face_P.cols());

            //     const auto d_specific_heat_capacity{gas.specific_heat_capacity.D_DT(face_T, face_P)};
            //     return ConvectionFieldPair{
            //         face_heat_flux_pos * d_specific_heat_capacity,
            //         face_mass_flux_neg * d_specific_heat_capacity};
            // }

            const FaceValuesContainer &face_heat_flux_pos;
            const FaceValuesContainer &face_heat_flux_neg;
            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_T;

        private:
            const ConvectionFieldPair init_convection_impl(const auto &face_T) const
            {
                return ConvectionFieldPair{
                    face_heat_flux_pos,
                    face_heat_flux_neg};
            }
        };

        struct Convection
        {
            using ConvectionAxes1 = SomeConvection<FaceValueAxes1>;
            using ConvectionAxes2 = SomeConvection<FaceValueAxes2>;

            const ConvectionAxes1 convection_axes1;
            const ConvectionAxes2 convection_axes2;

            template <typename RatesFactory_t>
            Convection(
                const cptr<RatesFactory_t> &rates_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : Convection{
                      rates_factory->get_heat_flow_in_axes1_pos(),
                      rates_factory->get_heat_flow_in_axes1_neg(),
                      rates_factory->get_heat_flow_in_axes2_pos(),
                      rates_factory->get_heat_flow_in_axes2_neg(),
                      temperature, pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Convection(Convection &&) noexcept = default;
            Convection(const Convection &) = default;

        protected:
            Convection(
                const auto &heat_flow_axes1_pos,
                const auto &heat_flow_axes1_neg,
                const auto &heat_flow_axes2_pos,
                const auto &heat_flow_axes2_neg,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : convection_axes1{
                      heat_flow_axes1_pos,
                      heat_flow_axes1_neg,
                      temperature, pressure},
                  convection_axes2{
                      heat_flow_axes2_pos,
                      heat_flow_axes2_neg,
                      temperature, pressure}
            {
            }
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

            const auto &temperature{temperature_field.get_temperature()};
            const auto &pressure{temperature_field.get_pressure()};
            return 
            std::make_unique<Solver_t>(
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
                grid2D,
                temperature,
                bc, cur_time);
        }
    };
} // GPN