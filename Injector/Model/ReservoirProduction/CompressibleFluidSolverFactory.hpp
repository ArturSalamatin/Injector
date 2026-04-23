/**
 * @file CompressibleFluidSolverFactory.hpp
 * @brief Фабрика солверов давления для сжимаемого флюида (жидкость).
 * @details Предоставляет статические методы @ref GPN::CompressibleFluidSolverFactory::create_solver_ptr для трёх
 *          типов управления скважиной:
 *          - @ref GPN::Wells::BotHoleRateControl — контроль по дебиту на забое;
 *          - @ref GPN::Wells::BotHolePresControl — контроль по давлению на забое;
 *          - @ref GPN::Wells::ResFlowProfileControl — контроль по профилю притока.
 *          Для каждого режима подбирается соответствующий тип солвера
 *          (WellRateControlSolver или Solver).
 */
#pragma once

#include <memory>
#include <vector>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/PhysicalField.hpp>

#include <Injector/Model/Well/WellReservoirFlowProfileControl.hpp>
#include <Injector/Model/Well/WellBottomHolePressureControl.hpp>
#include <Injector/Model/Well/WellBottomHoleRateControl.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>

#include <Injector/Solver/FullImplicit/Solver.hpp>
#include <Injector/Solver/FullImplicit/WellRateControlSolver.hpp>
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/InitialCondition.hpp>

namespace GPN
{
    /**
     * @brief Фабрика солверов давления для сжимаемого флюида.
     * @details Содержит защищённые вспомогательные методы для построения
     *          скорректированной сжимаемости среды и начального состояния,
     *          а также публичные перегрузки @ref create_solver_ptr для
     *          каждого типа управления скважиной.
     */
    struct CompressibleFluidSolverFactory
    {
    protected:
        /**
         * @brief Вычисляет скорректированную сжимаемость среды.
         * @details К значениям сжимаемости в непроницаемых слоях прибавляется 1,
         *          чтобы солвер корректно обрабатывал узлы в непроницаемых пластах
         *          (давление в них остаётся фиксированным).
         * @tparam Well_t Тип скважины (содержит grid_type, rock_field_props).
         * @param well Объект скважины.
         * @return Объект @ref Properties::MediumCompressibility со скорректированными значениями.
         */
        template <typename Well_t>
        const static auto make_corrected_compressibility(const Well_t &well)
        {
            using Grid2D_t = Well_t::grid_type;
            const auto &is_permeable{well.rock_field_props.base_hydrodynamics.is_permeable.log_vals};
            const auto &compressibility{well.rock_field_props.medium_compressibility.values()};
            return Properties::MediumCompressibility{
                Properties::Field<Grid2D_t>{
                    compressibility.colwise() + (1.0 - is_permeable),
                    well.grid2D_rocks}};
        }
        /**
         * @brief Формирует начальное условие для солвера давления.
         * @details Использует начальный момент времени истории и внешнее давление
         *          из параметров коллектора.
         * @tparam Well_t Тип скважины.
         * @param well Объект скважины.
         * @return Объект начального условия для инициализации солвера.
         */
        template <typename Well_t>
        const static auto make_initial_state(const Well_t &well)
        {
            return EqSolver::Problem::ICFactory(
                well.history->start_time,
                well.grid2D_rocks,
                well.rock_field_props.base_hydrodynamics.ext_pressure);
        }

    public:
        /**
         * @brief Создаёт солвер давления для скважины с управлением по дебиту на забое.
         * @details Использует @ref EqSolver::FullImplicit::WellRateControlSolver,
         *          который обеспечивает граничное условие II рода на западной границе.
         * @tparam History_t Тип истории режима.
         * @tparam Fluid_t Тип флюида.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @tparam CrossFlow_t Тип поперечного тока.
         * @tparam FluidField_t Тип поля флюида (предоставляет face_mobility).
         * @param well Объект скважины с управлением по дебиту на забое.
         * @param fluid_field Поле флюида (источник подвижности на гранях).
         * @return Разделяемый указатель на созданный солвер.
         */
        template <
            typename History_t,
            typename Fluid_t,
            typename Grid2D_t,
            typename CrossFlow_t,
            typename FluidField_t>
        static auto create_solver_ptr(
            const Wells::BotHoleRateControl::WellBottomHoleRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
            const FluidField_t &fluid_field)
        {
            using Well_t = Wells::BotHoleRateControl::WellBottomHoleRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                EqSolver::FullImplicit::WellRateControlSolver<
                    Grid2D_t, Properties::MediumCompressibility<Grid2D_t>, EqSolver::EmptyConvectionField, hydro_bc_type,
                    Well_t>;

            const hydro_bc_type &bc{*(well.hydro_bc)};
            const auto initial_state{make_initial_state(well)};
            const auto ptr_rates_factory{std::make_shared<EqSolver::EmptyConvectionField>()};
            const Properties::MediumCompressibility corrected_compressibility{make_corrected_compressibility(well)};
            auto solver_ptr{std::make_shared<Solver_t>(
                fluid_field.face_mobility,
                well.grid2D_rocks,
                corrected_compressibility,
                ptr_rates_factory, initial_state,
                bc, well, well.history->start_time)};

            return solver_ptr;
        }

        /**
         * @brief Создаёт солвер давления для скважины с управлением по давлению на забое.
         * @details Использует стандартный @ref EqSolver::FullImplicit::Solver
         *          с граничным условием I рода на западной границе.
         * @tparam History_t Тип истории режима.
         * @tparam Fluid_t Тип флюида.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @tparam CrossFlow_t Тип поперечного тока.
         * @tparam FluidField_t Тип поля флюида.
         * @param well Объект скважины с управлением по давлению на забое.
         * @param fluid_field Поле флюида (источник подвижности на гранях).
         * @return Разделяемый указатель на созданный солвер.
         */
        template <
            typename History_t,
            typename Fluid_t,
            typename Grid2D_t,
            typename CrossFlow_t,
            typename FluidField_t>
        static auto create_solver_ptr(
            const Wells::BotHolePresControl::WellBottomHolePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
            const FluidField_t &fluid_field)
        {
            using Well_t = Wells::BotHolePresControl::WellBottomHolePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                EqSolver::FullImplicit::Solver<
                    Grid2D_t, Properties::MediumCompressibility<Grid2D_t>, EqSolver::EmptyConvectionField, hydro_bc_type>;

            const hydro_bc_type &bc{*(well.hydro_bc)};
            const auto initial_state{make_initial_state(well)};
            const auto ptr_rates_factory{std::make_shared<EqSolver::EmptyConvectionField>()};
            const Properties::MediumCompressibility corrected_compressibility{make_corrected_compressibility(well)};

            auto solver_ptr{std::make_shared<Solver_t>(
                fluid_field.face_mobility,
                well.grid2D_rocks,
                corrected_compressibility,
                ptr_rates_factory, initial_state,
                bc, well.history->start_time)};

            return solver_ptr;
        }

        /**
         * @brief Создаёт солвер давления для скважины с управлением по профилю
         *        притока в коллекторе.
         * @details Использует стандартный @ref EqSolver::FullImplicit::Solver
         *          с граничным условием I рода на западной границе.
         * @tparam History_t Тип истории режима.
         * @tparam Fluid_t Тип флюида.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @tparam CrossFlow_t Тип поперечного тока.
         * @tparam FluidField_t Тип поля флюида.
         * @param well Объект скважины с управлением по профилю притока.
         * @param fluid_field Поле флюида (источник подвижности на гранях).
         * @return Разделяемый указатель на созданный солвер.
         */
        template <
            typename History_t,
            typename Fluid_t,
            typename Grid2D_t,
            typename CrossFlow_t,
            typename FluidField_t>
        static auto create_solver_ptr(
            const Wells::ResFlowProfileControl::WellReservoirFlowProfileControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t> &well,
            const FluidField_t &fluid_field)
        {
            using Well_t = Wells::ResFlowProfileControl::WellReservoirFlowProfileControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;

            using hydro_bc_type = typename Well_t::hydro_bc_type;

            using Solver_t =
                EqSolver::FullImplicit::Solver<
                    Grid2D_t, Properties::MediumCompressibility<Grid2D_t>, EqSolver::EmptyConvectionField, hydro_bc_type>;

            const hydro_bc_type &bc{*(well.hydro_bc)};
            const auto initial_state{make_initial_state(well)};
            const auto ptr_rates_factory{std::make_shared<EqSolver::EmptyConvectionField>()};
            const Properties::MediumCompressibility corrected_compressibility{make_corrected_compressibility(well)};

            auto solver_ptr{std::make_shared<Solver_t>(
                fluid_field.face_mobility,
                well.grid2D_rocks,
                corrected_compressibility,
                ptr_rates_factory, initial_state,
                bc, well.history->start_time)};

            return solver_ptr;
        }
    };
} // GPN
