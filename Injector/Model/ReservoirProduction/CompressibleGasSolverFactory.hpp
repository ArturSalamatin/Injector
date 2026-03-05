#pragma once

#include <memory>
#include <vector>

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

        template <
            typename Grid2D_rocks_t,
            typename Gas_t,
            typename Temperature_t>
        struct Capacity
        {
            Capacity(
                const auto &porosity,
                const Gas_t &gas,
                const Temperature_t &temperature,
                const auto &s_permeable)
                : porosity{porosity.values()},
                  gas{gas},
                  T{temperature},
                  is_permeable{is_permeable.log_vals}
            {
                assert(T.rows() == is_permeable.rows());
                assert(porosity.rows() == is_permeable.rows());
                assert(porosity.cols() == is_permeable.rows());
            }

            /// @brief generates the product porosity*density
            /// for the given fields of T and P
            auto capacity(const auto &P) const
            {
                return ((porosity.values() * gas.density(T, P).array()).colwise() + (1.0-is_permeable)).eval();
            }

            /// @brief generates the product porosity*density
            /// for the given fields of T and P
            auto D_DP(const auto &P) const
            {
                return ((porosity.values() * gas.density.D_DP(T, P).array()).colwise() + (1.0-is_permeable)).eval();
            }

            const GridNodeValues2D &porosity;
            const LogValuesContainer &is_permeable;
            const Gas_t &gas;
            const Temperature_t &T;
        };

    public:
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
                    Grid2D_t, Properties::Porosity<Grid2D_t>, hydro_bc_type>;

            const hydro_bc_type &bc{*(well.hydro_bc)};
            const auto& is_permeable{well.rock_field_props.base_hydrodynamics.is_permeable};
            const auto initial_state{make_initial_state(well)};
            const auto capacity{Utils::Utils::make_corrected_capacity_term(
                is_permeable, well.grid2D_rocks)};

            auto solver_ptr{std::make_shared<Solver_t>(
                fluid_field.face_permeability,
                well.grid2D_rocks,
                capacity,
                initial_state,
                bc, well.history->start_time)};

            return solver_ptr;

            // return Solver_t{
            //     fluid_field.face_mobility,
            //     well.grid2D_rocks,
            //     porosity,
            //     ptr_rates_factory, initial_state,
            //     bc, well.history->start_time};
        }
    };
} // GPN