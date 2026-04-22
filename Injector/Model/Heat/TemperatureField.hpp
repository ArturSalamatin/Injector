/**
 * @file TemperatureField.hpp
 * @brief Поле температуры на двумерной сетке пласта и скважины.
 * @details Агрегирует решатель уравнения теплопереноса, хранит текущее
 *          и предыдущее поля температуры, а также историю состояний.
 */
#pragma once

#include <numbers>
#include <memory>
#include <type_traits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleFluidSolverFactory.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>
#include <Injector/Model/Heat/CompressibleGasTempSolverFactory.hpp>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/EquationView.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace Heat
    {
        /**
         * @brief Поле температуры в двумерной области (пласт + скважина).
         * @details Создаёт и запускает полностью неявный решатель уравнения теплопереноса
         *          на каждом временном шаге. Хранит текущее поле температуры по ссылке
         *          на внешний массив и предыдущее поле (значение на начало шага).
         * @tparam CollectorHeatDataFactory_t Фабрика тепловых свойств коллектора.
         * @tparam FlowFactory_t Фабрика потоков массы (компрессируемый/несжимаемый флюид).
         * @tparam Grid2D_t Тип двумерной сетки.
         * @tparam Fluid_t Тип флюида (PointGas, FieldGas, PhasePropertiesJT и т.д.).
         * @tparam History_t Тип истории (набора временных шагов).
         */
        template <
            typename CollectorHeatDataFactory_t,
            typename FlowFactory_t,
            typename Grid2D_t, typename Fluid_t, typename History_t>
        struct TemperatureField
        {

            /**
             * @brief Накопленное решение: история времён и состояний поля температуры.
             */
            struct Solution
            {
                /**
                 * @brief Конструктор, резервирует память по размеру истории.
                 * @param history Указатель на историю временных шагов.
                 */
                Solution(const auto history)
                {
                    times.reserve(history->size());
                    states.reserve(history->size());
                }

                /** @brief Вектор моментов времени, соответствующих сохранённым состояниям. */
                std::vector<RealType> times;
                /** @brief Вектор двумерных состояний поля температуры. */
                std::vector<EqSolver::State::State2D> states;
            };

            /**
             * @brief Тип члена Джоуля–Томсона.
             * @details Для PointGas используется заглушка EmptyJT, для остальных флюидов —
             *          полный вклад JT от фабрики потоков.
             */
            using JT_t = std::conditional_t<
                std::is_same_v<Fluid_t, PhasePointProperties::PointGas>,
                GPN::EqSolver::EmptyJT,
                CompressibleGasTempSolverFactory::JT<FlowFactory_t>>;

            /**
             * @brief Тип полностью неявного решателя уравнения теплопереноса.
             */
            using Solver_t = GPN::EqSolver::Heat::FullImplicit::FullImplicitSolver<
                Grid2D_t,
                CompressibleGasTempSolverFactory::Capacity<CollectorHeatDataFactory_t>,
                CompressibleGasTempSolverFactory::Laplace<CollectorHeatDataFactory_t>,
                CompressibleGasTempSolverFactory::Convection<FlowFactory_t>,
                HeatBC<FlowFactory_t>,
                JT_t>;

            /**
             * @brief Конструктор поля температуры.
             * @param start_time Начальный момент времени.
             * @param collector_heat_data_factory Фабрика тепловых свойств коллектора.
             * @param mass_flux_factory Фабрика массовых потоков флюида на гранях.
             * @param bc Граничные условия уравнения теплопереноса.
             * @param history История временных шагов моделирования.
             * @param grid2D Двумерная сетка расчётной области.
             * @param overall_temperature Ссылка на внешний массив температуры (изменяется in-place).
             * @param overall_pressure Поле давления на текущем временном шаге (только чтение).
             */
            TemperatureField(
                const RealType start_time,
                const CollectorHeatDataFactory_t &
                    collector_heat_data_factory,
                const cptr<FlowFactory_t> mass_flux_factory,
                const Heat::HeatBC<FlowFactory_t> &bc,
                const cptr<History_t> history,
                const cptr<Grid2D_t> grid2D,
                GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure)
                : fluid{collector_heat_data_factory.fluid()},
                  collector_heat_data_factory{collector_heat_data_factory},
                  mass_flux_factory{mass_flux_factory},
                  bc{bc},
                  current_time{start_time},
                  grid2D{grid2D},
                  // initialize reference
                  T{overall_temperature},
                  // copy value
                  T_prev{overall_temperature},
                  // initialize const reference
                  overall_pressure{overall_pressure},
                  first_size{grid2D->first_coord().mesh_size()},
                  second_size{grid2D->second_coord().mesh_size()},
                  solution{history}
            {
                save_state();
            }

            /** @brief Накопленное решение (история поля температуры). */
            Solution solution;

            /**
             * @brief Сохраняет текущее поле температуры и момент времени в историю решения.
             */
            void save_state()
            {
                /*Properties::Pressure<Grid2D_t>*/
                solution.times.push_back(current_time);
                solution.states.emplace_back(get_temperature());
            }

            /**
             * @brief Вычисляет поле температуры для нового временного шага.
             * @details Создаёт решатель, продвигает его на шаг @p time_step,
             *          обновляет текущее и предыдущее поля температуры,
             *          затем продвигает внутренний счётчик времени.
             * @tparam HistoryRecord_t Тип записи истории, содержащей допустимый шаг времени.
             * @param time_step Размер временного шага интегрирования.
             * @param history_record Запись истории для текущего шага (проверяется assert).
             */
            template <
                typename HistoryRecord_t>
            void set_temperature_field(
                const RealType time_step,
                const HistoryRecord_t &history_record)
            {
                solver =
                    CompressibleGasTempSolverFactory::create_solver_ptr(
                        fluid, *this, mass_flux_factory,
                        collector_heat_data_factory, bc,
                        current_time, grid2D);
                solver->advance(time_step);
                // update the temperature field first, then save as T_prev
                // so that previous_temperature() returns T_n (= the initial guess
                // for the just-completed step) and matches Base::guess
                T = get_solver()->get_state().cur_state;
                T_prev = T;

                set_time(time_step, history_record);
            }

            /**
             * @brief Возвращает текущее поле температуры.
             * @return Ссылка на двумерный массив температур (GridNodeValues2D).
             */
            const auto &get_temperature() const
            {
                return T;
            }

            /**
             * @brief Возвращает текущее поле температуры (T_n+1 после последнего шага).
             * @return Константная ссылка на GridNodeValues2D.
             */
            const GridNodeValues2D &current_temperature() const
            {
                return T;
            }

            /**
             * @brief Возвращает поле температуры на начало последнего завершённого шага (T_n).
             * @return Константная ссылка на GridNodeValues2D.
             */
            const GridNodeValues2D &previous_temperature() const
            {
                return T_prev;
            }

            /**
             * @brief Возвращает текущее поле давления.
             * @return Константная ссылка на внешний двумерный массив давлений.
             */
            const auto &get_pressure() const
            {
                return overall_pressure;
            }

            /**
             * @brief Возвращает сырой указатель на внутренний решатель.
             * @return Константный указатель на Solver_t.
             */
            const auto get_solver() const
            {
                return solver.get();
            }

        private:
            /** @brief Указатель на решатель текущего временного шага. */
            std::unique_ptr<Solver_t> solver;
            /** @brief Число ячеек по первой координате сетки. */
            const ptrdiff_t first_size;
            /** @brief Число ячеек по второй координате сетки. */
            const ptrdiff_t second_size;

        protected:
            /** @brief Ссылка на флюид, заполняющий пористую среду. */
            const Fluid_t &fluid;
            /** @brief Ссылка на фабрику тепловых свойств коллектора. */
            const CollectorHeatDataFactory_t &
                collector_heat_data_factory;
            /** @brief Фабрика массовых потоков на гранях контрольных объёмов. */
            const cptr<FlowFactory_t> mass_flux_factory;
            /** @brief Граничные условия уравнения теплопереноса. */
            const Heat::HeatBC<FlowFactory_t> &bc;
            /** @brief Ссылка на внешнее поле давления (только чтение). */
            const GridNodeValues2D &overall_pressure;
            /** @brief Ссылка на внешний массив температуры (изменяется решателем in-place). */
            GridNodeValues2D &T;
            /** @brief Копия поля температуры на начало текущего шага (T_n). */
            GridNodeValues2D T_prev;
            /** @brief Текущий момент времени моделирования. */
            RealType current_time;
            /** @brief Двумерная сетка расчётной области. */
            const cptr<Grid2D_t> grid2D;

            /**
             * @brief Обновляет внутренний счётчик времени.
             * @details Проверяет, что @p time_step не превышает допустимый шаг из записи истории.
             * @tparam HistoryRecord_t Тип записи истории.
             * @param time_step Выполненный шаг интегрирования.
             * @param history_record Запись истории с допустимым максимальным шагом.
             */
            template <typename HistoryRecord_t>
            void set_time(
                const RealType time_step,
                const HistoryRecord_t &history_record)
            {
                assert(time_step <= history_record.time_step);
                current_time += time_step;
            }
        };
    } // Hydrodynamic
} // GPN