#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>

namespace GPN
{
    struct CompressibleGasTempSolverFactory
    {
        template <typename Gas_t>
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
                const auto /*MediumHeatVolumetricCapacity<Grid2D_t>::values()*/ &solid_vol_heat_capacity,
                const auto /*Porosity<Grid2D_t>::values()*/ &porosity,
                const auto /*StructuredGrid2D<>::volumes()*/ &volumes,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : solid_heat_capacity{(1.0 - porosity.array()) * volumes.array() * solid_vol_heat_capacity.array()},
                  pore_volume{porosity.array() * volumes.array()},
                  gas{gas},
                  init_T{init_T},
                  P{pressure}
            {
                assert(pore_volume.rows() == volumes.rows());
                assert(pore_volume.cols() == volumes.cols());
                assert(init_T.rows() == volumes.rows());
                assert(init_T.cols() == volumes.cols());
                assert(pressure.rows() == volumes.rows());
                assert(pressure.cols() == volumes.cols());
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Capacity(Capacity &&) noexcept = default;
            Capacity(const Capacity &) = delete;

            /// @brief generates the "energy" value:
            /// T*V*(m*rho*heat_capacity + (1-m)*rho*heat_capacity)
            /// for the given fields of T (argument) and P (set in ctor)
            /// @param T current (guess) temperature field
            const GridNodeValues2D operator()(const auto &T) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return T * ((pore_volume.array() * gas.volumetric_heat_capacity(T, P)).colwise() + solid_heat_capacity);
            }

            /// @brief generates the "energy" value:
            /// T*V*(m*rho*heat_capacity + (1-m)*rho*heat_capacity)
            /// for the initial fields of T (argument) and P (set in ctor)
            const GridNodeValues2D init_capacity() const
            {
                return operator()(init_T);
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
            // calculated in ctor,
            // takes volumes into account
            const GridNodeValues2D pore_volume;
            // the product (1-m)*rho*c*V
            const GridNodeValues2D solid_heat_capacity;
            const Gas_t &gas;
            // the stationary temperature field,
            // initial temperature - to the start of integration step
            const GridNodeValues2D &init_T;
            // pressure field at the start of integration step
            const GridNodeValues2D &P;
        };

        /// @brief Approximate values of serached-for field at cell faces
        /// with axes2 as face normal
        struct FaceValueAxes2
        {
            FaceValueAxes2() noexcept = default;
            FaceValueAxes2(const FaceValueAxes2 &) noexcept = default;
            FaceValueAxes2(FaceValueAxes2 &&) noexcept = default;

        protected:
            static auto face_value(const auto &field)
            {
                const ptrdiff_t size{field.cols() - 1ll};
                return ((field.leftCols(size) + field.rightCols(size)) / 2.0).eval();
            }
            static auto multiplier(
                const auto &face_heat_conductivity,
                const auto &face_area)
            {
                return face_heat_conductivity.array().colwise() * face_area.array();
            }
        };

        /// @brief Approximate values of serached-for field at cell faces
        /// with axes1 as face normal
        struct FaceValueAxes1
        {
            FaceValueAxes1() noexcept = default;
            FaceValueAxes1(const FaceValueAxes1 &) noexcept = default;
            FaceValueAxes1(FaceValueAxes1 &&) noexcept = default;

        protected:
            static auto face_value(const auto &field)
            {
                const ptrdiff_t size{field.rows() - 1ll};
                return ((field.topRows(size) + field.bottomRows(size)) / 2.0).eval();
            }

            static auto multiplier(
                const auto &face_heat_conductivity,
                const auto &face_area)
            {
                return face_heat_conductivity.array().rowwise() * face_area.transpose().array();
            }
        };

        template <typename Gas_t, typename FaceValueAxes_t>
        struct SomeLaplace : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            SomeLaplace(
                const auto &face_heat_conductivity,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure,
                const auto &face_area)
                : FaceValueAxes_t{},
                  face_heat_conductivity{Base::multiplier(face_heat_conductivity, face_area)},
                  //      gas{gas},
                  face_P{Base::face_value(pressure)},
                  face_init_T{Base::face_value(init_T)}
            {
                assert(face_P.rows() == face_heat_conductivity.rows());
                assert(face_P.cols() == face_heat_conductivity.cols());
                assert(face_init_T.rows() == face_heat_conductivity.rows());
                assert(face_init_T.cols() == face_heat_conductivity.cols());
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            SomeLaplace(SomeLaplace &&) noexcept = default;
            SomeLaplace(const SomeLaplace &) = default;

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const FaceValuesContainer operator()(const auto &T) const
            {
                return init_diffusion_impl(Base::face_value(T));
            }

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const FaceValuesContainer init_diffusion() const
            {
                return init_diffusion_impl(face_init_T);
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

            // calculated in ctor,
            // takes volumes into account
            const FaceValuesContainer face_heat_conductivity;
            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_init_T;
            //    const Gas_t &gas;

        private:
            const FaceValuesContainer &init_diffusion_impl(const auto &face_T) const
            {
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return face_heat_conductivity;
            }
        };

        template <typename Gas_t>
        struct Laplace
        {
            using LaplaceAxes1 = SomeLaplace<Gas_t, FaceValueAxes1>;
            using LaplaceAxes2 = SomeLaplace<Gas_t, FaceValueAxes2>;

            std::unique_ptr<LaplaceAxes1> laplace_axes1;
            std::unique_ptr<LaplaceAxes2> laplace_axes2;

            template <
                typename FaceHeatConducivity_t /*FaceProperties::HeatConductivity */,
                typename Grid2D_t>
            Laplace(
                const FaceHeatConducivity_t &face_heat_conductivity,
                const Grid2D_t &grid,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : Laplace{
                      face_heat_conductivity.face_vals_axes1,
                      face_heat_conductivity.face_vals_axes2,
                      grid.first_coord().volumes(),
                      grid.second_coord().volumes(),
                      gas,
                      init_T,
                      pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;

            Laplace(
                const auto &face_heat_conductivity_axes1,
                const auto &face_heat_conductivity_axes2,
                const auto &face_area_axes1,
                const auto &face_area_axes2,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : laplace_axes1{std::make_unique<LaplaceAxes1>(
                      face_heat_conductivity_axes1,
                      gas, init_T, pressure,
                      face_area_axes2)},
                  laplace_axes2{std::make_unique<LaplaceAxes2>(
                      face_heat_conductivity_axes2,
                      gas, init_T, pressure,
                      face_area_axes1)}
            {
            }
        };

        template <typename Gas_t, typename FaceValueAxes_t>
        struct SomeConvection : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            struct ConvectionFieldPair
            {
                ConvectionFieldPair(const auto &pos, const auto &neg)
                    : pos{pos}, neg{neg}
                {
                }
                ConvectionFieldPair(FaceValuesContainer &&pos, FaceValuesContainer &&neg)
                    : pos{std::move(pos)}, neg{std::move(neg)}
                {
                }
                const FaceValuesContainer pos, neg;
            };

            SomeConvection(
                const auto &face_mass_flux_pos,
                const auto &face_mass_flux_neg,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  face_mass_flux_pos{face_mass_flux_pos},
                  face_mass_flux_neg{face_mass_flux_neg},
                  gas{gas},
                  face_P{Base::face_value(pressure)},
                  face_init_T{Base::face_value(init_T)}
            {
                assert(face_mass_flux_neg.rows() == face_mass_flux_pos.rows());
                assert(face_mass_flux_neg.cols() == face_mass_flux_pos.cols());
                //    assert(face_P.rows() == face_mass_flux_pos.rows());
                //    assert(face_P.cols() == face_mass_flux_pos.cols());
                //    assert(face_init_T.rows() == face_mass_flux_pos.rows());
                //    assert(face_init_T.cols() == face_mass_flux_pos.cols());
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
                return init_convection_impl(face_init_T);
            }

            /// @brief generates the product mass_q*D_specific_heat_capacity/D_T
            /// for the given fields of T and P
            const ConvectionFieldPair D_DT(const auto &T) const
            {
                const FieldTD::T face_T{Base::face_value(T)};
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());

                const auto d_specific_heat_capacity{gas.specific_heat_capacity.D_DT(face_T, face_P)};
                return ConvectionFieldPair{
                    face_mass_flux_pos * d_specific_heat_capacity,
                    face_mass_flux_neg * d_specific_heat_capacity};
            }

            const FaceValuesContainer &face_mass_flux_pos;
            const FaceValuesContainer &face_mass_flux_neg;
            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_init_T;
            const Gas_t &gas;

        private:
            const ConvectionFieldPair init_convection_impl(const auto &face_T) const
            {
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                const auto specific_heat_capacity{gas.specific_heat_capacity(face_T, face_P)};
                return ConvectionFieldPair{
                    face_mass_flux_pos * specific_heat_capacity,
                    face_mass_flux_neg * specific_heat_capacity};
            }
        };

        template <typename Gas_t>
        struct Convection
        {
            using ConvectionAxes1 = SomeConvection<Gas_t, FaceValueAxes1>;
            using ConvectionAxes2 = SomeConvection<Gas_t, FaceValueAxes2>;

            const ConvectionAxes1 convection_axes1;
            const ConvectionAxes2 convection_axes2;

            template <typename RatesFactory_t>
            Convection(
                const RatesFactory_t &rates_factory,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : Convection{
                      rates_factory.get_heat_flow_in_axes1_pos(),
                      rates_factory.get_heat_flow_in_axes1_neg(),
                      rates_factory.get_heat_flow_in_axes2_pos(),
                      rates_factory.get_heat_flow_in_axes2_neg(),
                      gas, init_T, pressure}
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
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : convection_axes1{
                      heat_flow_axes1_pos,
                      heat_flow_axes1_neg,
                      gas, init_T, pressure},
                  convection_axes2{
                      heat_flow_axes2_pos,
                      heat_flow_axes2_neg,
                      gas, init_T, pressure}
            {
            }
        };

        template <
            typename Gas_t,
            typename TemperatureField_t,
            typename FluidRatesFactory_t,
            typename HeatFaceConductivity_t,
            typename RockFieldProps_t,
            typename BC_t,
            typename Grid2D_t>
        static auto create_solver_ptr(
            const Gas_t &gas,
            const TemperatureField_t /*Heat::TemperatureField*/ &temperature_field,
            const FluidRatesFactory_t & /*GasFaceProperties::CompressibleGasRatesFactory*/
                rates_factory,
            const HeatFaceConductivity_t &face_heat_conductivity,
            const RockFieldProps_t &rock_field_props,
            const auto &heat_props,
            const BC_t &bc,
            const RealType cur_time,
            const cptr<Grid2D_t> grid2D)
        {
            using Solver_t = typename TemperatureField_t::Solver_t;

            const auto init_T{temperature_field.get_temperature()};
            const auto pressure{temperature_field.get_pressure()};
            return std::make_shared<Solver_t>(
                Capacity{
                    heat_props.solid_vol_heatcapacity.values(),
                    rock_field_props.porosity.values(),
                    grid2D->volumes(),
                    gas,
                    init_T,
                    pressure},
                Laplace{
                    face_heat_conductivity,
                    *grid2D,
                    gas,
                    init_T,
                    pressure},
                Convection{
                    rates_factory,
                    gas,
                    init_T,
                    pressure},
                grid2D,
                init_T,
                bc, cur_time);
        }
    };
} // GPN