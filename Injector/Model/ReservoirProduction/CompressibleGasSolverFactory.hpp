#pragma once

#include <memory>
#include <vector>
#include <iostream>

#include <Injector/Grids/Defines.h>

#include <Injector/Model/ReservoirProduction/SolverUtils.hpp>

#include <Injector/Properties/PhysicalField.hpp>

#include <Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp>
// #include <Injector/Model/Well/WellBottomHolePressureControl.hpp>
// #include <Injector/Model/Well/WellBottomHoleRateControl.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasSolver.hpp>

#include <Injector/Solver/FullImplicit/SimpleIterationSolver.hpp>
// #include <Injector/Solver/FullImplicit/WellRateControlSolver.hpp>
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/InitialCondition.hpp>

namespace GPN
{
    struct CompressibleGasSolverFactory
    {
    protected:
        template <typename Well_t>
        const static auto make_initial_state(const Well_t &well)
        {
            return EqSolver::Problem::ICFactory(
                well.history->start_time,
                well.grid2D_rocks,
                well.rock_field_props.base_hydrodynamics.ext_pressure);
        }

    public:
        template <
            typename Gas_t>
        struct Capacity
        {
            /// @brief
            /// @param porosity porosity of every cell, 2D ArrayXX
            /// @param gas concrete fluid that flows in layers and well
            /// @param temperature of every grid cell, 2D ArrayXX
            /// @param is_permeable log-vector indicator of permeable layers
            /// @param volumes of grid cells, 2D ArrayXX
            Capacity(
                const auto &porosity,
                const Gas_t &gas,
                auto &&temperature,
                auto &&init_P,
                const auto &is_permeable,
                const auto &volumes)
                : porosity{porosity.array() * volumes.array()},
                  gas{gas},
                  T{std::move(temperature)},
                  init_P{std::move(init_P)},
                  is_permeable{is_permeable}
            {
                assert(porosity.rows() == volumes.rows());
                assert(porosity.cols() == volumes.cols());
                assert(is_permeable.rows() == volumes.rows());
                assert(T.rows() == volumes.rows());
                assert(T.cols() == volumes.cols());
                assert(init_P.rows() == volumes.rows());
                assert(init_P.cols() == volumes.cols());
                for (auto row{0ll}; row < porosity.rows(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                    {
                        for (auto col{0ll}; col < porosity.cols(); ++col)
                            assert(porosity(row, col) == 0.0);
                    }
                }
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Capacity(Capacity &&) noexcept = default;
            Capacity(const Capacity &) = delete;

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            const auto operator()(const auto &P) const
            {
                return ((porosity.array() * gas.density(T, P)).colwise() + (1.0 - is_permeable)).eval();
            }

            /// @brief generates the product volume*porosity*rho
            /// for the given fields of T and P
            auto init_capacity() const
            {
                assert(T.rows() == init_P.rows());
                assert(T.cols() == init_P.cols());
                return operator()(init_P);
            }

            /// @brief generates the product volume*porosity*D_rho/D_P
            /// for the given fields of T and P
            auto D_DP(const auto &P) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return ((porosity.array() * gas.density.D_DP(T, P)).colwise() + (1.0 - is_permeable)).eval();
            }

            // calculated in ctor,
            // takes volumes into account
            const GridNodeValues2D porosity;
            // the stationary temperature field,
            // initial temperature - to the start of integration step
            const GridNodeValues2D T;
            // pressure field to the start of integration step
            const GridNodeValues2D init_P;
            const LogValuesContainer &is_permeable;
            const Gas_t &gas;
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
            const FluidField_t &fluid_field)
        {
            using Well_t = GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl<
                History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                EqSolver::IterativeSolvers::SimpleIterationSolver<
                    Grid2D_t, Capacity<Fluid_t>, hydro_bc_type>;

            const hydro_bc_type &bc{*(well.hydro_bc)};
            const auto &is_permeable{well.rock_field_props.base_hydrodynamics.is_permeable};
            const auto initial_pressure_state{make_initial_state(well)};
            const auto initial_temperature_state{initial_pressure_state};

            Capacity capacity(
                well.rock_field_props.porosity.values(),
                well.fluid,
                initial_temperature_state.cur_state,
                initial_pressure_state.cur_state,
                well.rock_field_props.base_hydrodynamics.is_permeable.log_vals,
                well.grid2D_rocks->volumes());

            auto solver_ptr{std::make_shared<Solver_t>(
                fluid_field.face_permeability,
                well.grid2D_rocks,
                std::move(capacity),
                initial_pressure_state,
                bc, well.history->start_time)};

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