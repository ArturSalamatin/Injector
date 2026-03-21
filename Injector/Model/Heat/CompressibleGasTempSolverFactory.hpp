#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    namespace Heat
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
                const GridNodeValues2D &pressure
                // ,
                // const auto &is_permeable
                )
                : solid_heat_capacity{(1.0 - porosity.array()) * volumes.array() * solid_vol_heat_capacity.array()},
                  pore_volume{porosity.array() * volumes.array()},
                  gas{gas},
                  init_T{init_T},
                  P{pressure}
            // , is_permeable{is_permeable}
            {
                assert(pore_volume.rows() == volumes.rows());
                assert(pore_volume.cols() == volumes.cols());
                assert(is_permeable.rows() == volumes.rows());
                assert(init_T.rows() == volumes.rows());
                assert(init_T.cols() == volumes.cols());
                assert(pressure.rows() == volumes.rows());
                assert(pressure.cols() == volumes.cols());
                for (auto row{0ll}; row < pore_volume.rows(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                    {
                        for (auto col{0ll}; col < pore_volume.cols(); ++col)
                            assert(pore_volume(row, col) == 0.0);
                    }
                }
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

            /// @brief generates dE/dT, i.e., the product V*m*D(T*volumetric_heat_capacity)/D_T
            /// for the given fields of T (argument) and P (set in ctor)
            const GridNodeValues2D D_DT(const auto &T) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return pore_volume.array() * (T.array() * gas.volumetric_heat_capacity.D_DT(T, P) +
                                              gas.volumetric_heat_capacity.(T, P));
            }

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
                  face_heat_conductivity{Base::multiplier(face_heat_conductivity, face_area)} gas{gas},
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
            SomeLaplace(const SomeLaplace &) = delete;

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

            /// @brief generates the product volume*porosity*D_rho/D_P
            /// for the given fields of T and P
            const FaceValuesContainer D_DT(const auto &T) const
            {
                const FieldTD::T face_T{Base::face_value(T)};
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return FaceValuesContainer::Zero(face_heat_conductivity.rows(), face_heat_conductivity.cols());
            }

            // calculated in ctor,
            // takes volumes into account
            const FaceValuesContainer face_heat_conductivity;
            // the stationary pressure field,
            // initial pressure - at the beginning of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            // temperature field at the beginning of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_init_T;
            const Gas_t &gas;

        private:
            const FaceValuesContainer &init_diffusion_impl(const auto &face_T) const
            {
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return face_heat_conductivity;
            }
        };


        template<typename Gas_t>
        struct Laplace
        {
            using LaplaceAxes1 = SomeLaplace<Gas_t, FaceValueAxes1>;
            using LaplaceAxes2 = SomeLaplace<Gas_t, FaceValueAxes2>;

            const LaplaceAxes1 laplace_axes1;
            const LaplaceAxes2 laplace_axes2;

            Laplace(
                const auto &face_heat_conductivity_axes1,
                const auto &face_heat_conductivity_axes2,
                const auto &face_area_axes1,
                const auto &face_area_axes2,
                const Gas_t &gas,
                const GridNodeValues2D &init_T,
                const GridNodeValues2D &pressure)
                : laplace_axes1{
                    face_heat_conductivity_axes1,
                    gas, init_T, pressure,
                    face_area_axes2}, 
                laplace_axes2{face_heat_conductivity_axes2,
                    gas, init_T, pressure,
                    face_area_axes1}
                {}
        };

    } // Heat

} // GPN