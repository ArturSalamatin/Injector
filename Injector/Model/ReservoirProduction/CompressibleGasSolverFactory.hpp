#pragma once

#include <memory>
#include <vector>
#include <iostream>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/ReservoirProduction/SolverUtils.hpp>

#include <Injector/Properties/PhysicalField.hpp>

#include <Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp>
// #include <Injector/Model/GasWell/WellBottomHolePressureControl.hpp>
// #include <Injector/Model/GasWell/WellBottomHoleRateControl.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasSolver.hpp>

#include <Injector/Solver/FullImplicit/SimpleIterationSolver.hpp>
// #include <Injector/Solver/FullImplicit/WellRateControlSolver.hpp>
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/InitialCondition.hpp>

namespace GPN
{
    struct CompressibleGasSolverFactory
    {
    public:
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
                const auto &porosity,
                const Gas_t &gas,
                const cMapGridNodeValues2D &temperature,
                const cMapGridNodeValues2D &init_P,
                const auto &is_permeable,
                const auto &volumes)
                : pore_volume{porosity.array() * volumes.array()},
                  gas{gas},
                  T{temperature},
                  init_P{init_P},
                  is_permeable_log{is_permeable}
            {
                assert(pore_volume.rows() == volumes.rows());
                assert(pore_volume.cols() == volumes.cols());
                assert(is_permeable.rows() == volumes.rows());
                assert(T.rows() == volumes.rows());
                assert(T.cols() == volumes.cols());
                assert(init_P.rows() == volumes.rows());
                assert(init_P.cols() == volumes.cols());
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

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            /// @param P current pressure field
            /// @return returns unity is the cell is imperemable, i.e., porosity == 0.0
            const GridNodeValues2D operator()(const auto &P) const
            {
                return (pore_volume * gas.density(T, P)).colwise() + (1.0 - is_permeable());
            }

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const GridNodeValues2D init_capacity() const
            {
                assert(T.rows() == init_P.rows());
                assert(T.cols() == init_P.cols());
                return operator()(init_P);
            }

            /// @brief generates the product pore_volume*D_rho/D_P
            /// for the given fields of T and P
            const GridNodeValues2D D_DP(const auto &P) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return pore_volume * gas.density.D_DP(T, P);
            }

            const auto& is_permeable() const
            {return is_permeable_log;}

        protected:
            // calculated in ctor,
            // takes volumes into account
            const GridNodeValues2D pore_volume;
            // the stationary temperature field,
            // initial temperature - to the start of integration step
            const cMapGridNodeValues2D T;
            // pressure field to the start of integration step
            const cMapGridNodeValues2D init_P;
            const LogValuesContainer &is_permeable_log;
            const Gas_t &gas;
        };

        template <typename Gas_t>
        struct Laplace
        {
            Laplace(
                const auto &face_permeability,
                const Gas_t &gas,
                const cMapGridNodeValues2D &temperature,
                const cMapGridNodeValues2D &init_P,
                const auto &is_permeable,
                const auto &face_area_axes2)
                : face_permeability{face_permeability.array().colwise() * face_area_axes2.array()},
                  gas{gas},
                  face_T{face_value(temperature)},
                  face_init_P{face_value(init_P)}
            {
                assert(is_permeable.rows() == face_permeability.rows());
                assert(face_T.rows() == face_permeability.rows());
                assert(face_T.cols() == face_permeability.cols());
                assert(face_init_P.rows() == face_permeability.rows());
                assert(face_init_P.cols() == face_permeability.cols());
                assert(is_permeable.rows() == face_permeability.rows());
                for (auto row{0ll}; row < face_permeability.rows(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                    {
                        for (auto col{0ll}; col < face_permeability.cols(); ++col)
                            assert(face_permeability(row, col) == 0.0);
                    }
                }
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const auto operator()(const auto &P) const
            {
                assert(face_T.rows() == P.rows());
                assert(face_T.cols() + 1ll == P.cols());
                return init_diffusion_impl(face_value(P));
            }

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const auto init_diffusion() const
            {
                assert(face_T.rows() == face_init_P.rows());
                assert(face_T.cols() == face_init_P.cols());
                return init_diffusion_impl(face_init_P);
            }

            /// @brief generates the product volume*porosity*D_rho/D_P
            /// for the given fields of T and P
            const auto D_DP(const auto &P) const
            {
                const FieldTD::P face_P{face_value(P)};
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return (face_permeability.array() * gas.K.D_DP(face_T, face_P)).eval();
            }

            // calculated in ctor,
            // takes volumes into account
            const FaceValuesContainer face_permeability;
            // the stationary temperature field,
            // initial temperature - to the start of integration step
            const FieldTD::T /*FaceValuesContainer*/ face_T;
            // pressure field to the start of integration step
            const FieldTD::P /*FaceValuesContainer*/ face_init_P;
            const Gas_t &gas;

        private:
            static auto face_value(const auto &field)
            {
                const ptrdiff_t size{field.cols() - 1ll};
                return ((field.leftCols(size) + field.rightCols(size)) / 2.0).eval();
            }

            const auto init_diffusion_impl(const auto &face_P) const
            {
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return (face_permeability.array() * gas.K(face_T, face_P)).eval();
            }
        };

        // template <
        //     typename History_t,
        //     typename Fluid_t,
        //     typename Grid2D_t,
        //     typename CrossFlow_t,
        //     typename FluidField_t>
        // static auto create_solver_ptr(
        //     const Wells::BotHoleRateControl::WellBottomHoleRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
        //     const FluidField_t &fluid_field)
        // {
        //     using Well_t = Wells::BotHoleRateControl::WellBottomHoleRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

        //     using hydro_bc_type = typename Well_t::hydro_bc_type;

        //     using Solver_t =
        //         EqSolver::FullImplicit::WellRateControlSolver<
        //             Grid2D_t, Properties::MediumCompressibility<Grid2D_t>, EqSolver::EmptyConvectionField, hydro_bc_type,
        //             Well_t>;

        //     const hydro_bc_type &bc{*(well.hydro_bc)};
        //     const auto initial_state{make_initial_state(well)};
        //     const auto ptr_rates_factory{std::make_shared<EqSolver::EmptyConvectionField>()};
        //     const Properties::MediumCompressibility corrected_compressibility{make_corrected_compressibility(well)};
        //     auto solver_ptr{std::make_shared<Solver_t>(
        //         fluid_field.face_mobility,
        //         well.grid2D_rocks,
        //         corrected_compressibility,
        //         ptr_rates_factory, initial_state,
        //         bc, well, well.history->start_time)};

        //     return solver_ptr;

        //     // return Solver_t{
        //     //     fluid_field.face_mobility,
        //     //     well.grid2D_rocks,
        //     //     corrected_compressibility,
        //     //     ptr_rates_factory, initial_state,
        //     //     bc, well, well.history->start_time};
        // }

        // template <
        //     typename History_t,
        //     typename Fluid_t,
        //     typename Grid2D_t,
        //     typename CrossFlow_t,
        //     typename FluidField_t>
        // static auto create_solver_ptr(
        //     const Wells::BotHolePresControl::WellBottomHolePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
        //     const FluidField_t &fluid_field)
        // {
        //     using Well_t = Wells::BotHolePresControl::WellBottomHolePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

        //     using hydro_bc_type = typename Well_t::hydro_bc_type;

        //     using Solver_t =
        //         EqSolver::FullImplicit::Solver<
        //             Grid2D_t, Properties::MediumCompressibility<Grid2D_t>, EqSolver::EmptyConvectionField, hydro_bc_type>;

        //     const hydro_bc_type &bc{*(well.hydro_bc)};
        //     const auto initial_state{make_initial_state(well)};
        //     const auto ptr_rates_factory{std::make_shared<EqSolver::EmptyConvectionField>()};
        //     const Properties::MediumCompressibility corrected_compressibility{make_corrected_compressibility(well)};

        //     auto solver_ptr{std::make_shared<Solver_t>(
        //         fluid_field.face_mobility,
        //         well.grid2D_rocks,
        //         corrected_compressibility,
        //         ptr_rates_factory, initial_state,
        //         bc, well.history->start_time)};

        //     return solver_ptr;

        //     // return Solver_t{
        //     //     fluid_field.face_mobility,
        //     //     well.grid2D_rocks,
        //     //     corrected_compressibility,
        //     //     ptr_rates_factory, initial_state,
        //     //     bc, well.history->start_time};
        // }

        template <
            typename History_t,
            typename Fluid_t,
            typename Grid2D_t,
            typename CrossFlow_t,
            typename FluidField_t>
        static auto create_solver_ptr(
            const GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl<
                History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
            const FluidField_t &fluid_field,
            const auto &temperature,
            const cMapGridNodeValues2D &pressure,
            const RealType cur_time)
        {
            using Well_t = GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl<
                History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

            using hydro_bc_type = typename Well_t::hydro_bc_type;
            using InitState_t = cMapGridNodeValues2D;

            using Solver_t =
                EqSolver::IterativeSolvers::SimpleIterationSolver<
                    Grid2D_t, Capacity<Fluid_t>, Laplace<Fluid_t>, hydro_bc_type>;

            const auto &grid2D_rocks{*(well.grid2D_rocks)};
            const auto &is_permeable{well.rock_field_props.base_hydrodynamics.is_permeable.log_vals};
            const auto mapped_temperature{grid2D_rocks.map(temperature)};

            Capacity capacity(
                well.rock_field_props.porosity.values(),
                well.fluid,
                mapped_temperature,
                pressure,
                is_permeable,
                grid2D_rocks.volumes());

            Laplace laplace(
                fluid_field.face_permeability.face_vals_axes2,
                well.fluid,
                mapped_temperature,
                pressure,
                is_permeable,
                grid2D_rocks.face_area_axes2.transpose());

            auto solver_ptr{std::make_shared<Solver_t>(
                std::move(capacity),
                std::move(laplace),
                well.grid2D_rocks,
                pressure,
                well, cur_time)};

            return solver_ptr;

            // return Solver_t{
            //     fluid_field.face_mobility,
            //     well.grid2D_rocks,
            //     capacity,
            //     ptr_rates_factory, initial_state,
            //     bc, well.history->start_time};
        }
    };
} // GPN