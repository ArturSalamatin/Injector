/**
 * @file SolverManager.hpp
 * @brief Менеджеры запуска численного интегрирования по временной истории.
 * @details Содержит SolverManager — универсальный менеджер для одного решателя,
 *          и SolverManagerGas — менеджер для связанной задачи расходов и температуры газовой скважины.
 */

#pragma once

#include <limits>
#include <iostream>

#include <Injector/Properties/LogsFactory.hpp>

namespace GPN
{
    namespace EqSolver
    {
        /**
         * @brief Менеджер запуска решателя по записям временной истории.
         * @details Итерирует по записям истории (History_t), вычисляет точный внутренний шаг
         *          времени и вызывает solver->advance(step) на каждом внутреннем шаге.
         *          После завершения каждой записи истории вызывает solver->save_state().
         * @tparam History_t Тип объекта истории, содержащего time_steps и методы advance()/record_id().
         * @tparam Solver_t Тип решателя с методами advance(tau) и save_state().
         */
        template <
            typename History_t,
            typename Solver_t>
        struct SolverManager
        {
            /**
             * @brief Конструктор менеджера.
             * @param history Указатель на объект временной истории.
             * @param solver Указатель на численный решатель.
             */
            SolverManager(
                const ptr<History_t> history,
                const ptr<Solver_t> solver)
                : history{history},
                  solver{solver}
            {
            }

            /**
             * @brief Запускает численное интегрирование по всем записям истории.
             * @details Для каждой записи истории вычисляет нечётное число внутренних шагов,
             *          обеспечивая, что суммарный шаг не превышает numerical_step.
             * @param numerical_step Максимальный допустимый шаг численной схемы по времени.
             */
            void run(const RealType numerical_step = std::numeric_limits<RealType>::max())
            {
                const ptrdiff_t size{history->size()};
                const auto &time_intervals{history->time_steps};
                // loop over the History entries
                for (ptrdiff_t t_step{0ll}; t_step < size; ++t_step)
                {
                    // set history pointer at the current record,
                    // so it pointed at the last record when the simulation is finished
                    history->advance();
                    // calculate the accurate time step
                    size_t internal_step_count{
                        static_cast<size_t>(
                            std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
                    if (internal_step_count % 2 == 0)
                        ++internal_step_count;
                    const RealType step{time_intervals[t_step] / internal_step_count};
                    // loop within the histroy entry
                    // with the numerical scheme time step
                    for (size_t id{0ull}; id < internal_step_count; ++id)
                        solver->advance(step);
                    solver->save_state();
                }
                assert(history->record_id() == history->size() - 1ll);
            }

            /** @brief Указатель на объект временной истории. */
            const ptr<History_t> history;
            /** @brief Указатель на численный решатель. */
            const ptr<Solver_t> solver;
        };

        /**
         * @brief Менеджер запуска связанной задачи расходов и температуры газовой скважины.
         * @details На каждом внутреннем шаге сначала обновляет поле потоков (rates_solver),
         *          затем решает задачу температуры (temperature_solver). После завершения
         *          записи истории вызывает temperature_solver->save_state().
         * @tparam History_t Тип объекта истории с методами advance(), get_current_record(), size(), time_steps.
         * @tparam RatesSolver_t Тип решателя задачи фильтрации с методом set_flow_field(cur_time, step).
         * @tparam TempSolver_t Тип решателя задачи теплопереноса с методами set_temperature_field(step, record) и save_state().
         */
        template <
            typename History_t,
            typename RatesSolver_t,
            typename TempSolver_t>
        struct SolverManagerGas
        {
            /**
             * @brief Конструктор менеджера для газовой скважины.
             * @param history Указатель на объект временной истории.
             * @param rates_solver Указатель на решатель задачи фильтрации (расходы/давление).
             * @param temperature_solver Указатель на решатель задачи теплопереноса.
             */
            SolverManagerGas(
                const ptr<History_t> history,
                const ptr<RatesSolver_t> rates_solver,
                const ptr<TempSolver_t> temperature_solver)
                : history{history},
                  rates_solver{rates_solver},
                  temperature_solver{temperature_solver}
            {
            }

            /**
             * @brief Запускает связанное интегрирование по всем записям истории.
             * @details Для каждой записи истории вычисляет нечётное число внутренних шагов
             *          и на каждом шаге последовательно вызывает rates_solver и temperature_solver.
             * @param numerical_step Максимальный допустимый шаг численной схемы по времени.
             */
            void run(const RealType numerical_step = std::numeric_limits<RealType>::max())
            {
                RealType cur_time{history->start_time};
                const ptrdiff_t size{history->size()};
                const auto &time_intervals{history->time_steps};
                // loop over the History entries
                for (ptrdiff_t t_step{0ll}; t_step < size; ++t_step)
                {
                    // set history pointer at the current record,
                    // so it pointed at the last record when the simulation is finished
                    history->advance();
                    const auto record{history->get_current_record()};
                    // calculate the accurate time step
                    size_t internal_step_count{
                        static_cast<size_t>(
                            std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
                    if (internal_step_count % 2 == 0)
                        ++internal_step_count;
                    const RealType step{time_intervals[t_step] / internal_step_count};
                    // loop within the histroy entry
                    // with the numerical scheme time step
                    bool early_stop{false};
                    for (size_t id{0ull}; id < internal_step_count; ++id)
                    {
                        try
                        {
                            rates_solver->set_flow_field(cur_time, step);
                            temperature_solver->set_temperature_field(step, record);
                        }
                        catch (const Logs::PhysicallyUnfeasibleRegime &e)
                        {
                            std::cerr << "\nWARNING: Simulation stopped early — physically "
                                         "unfeasible regime detected at t="
                                      << cur_time << " s.\n"
                                      << e.what() << "\n"
                                      << "Partial results up to t=" << cur_time
                                      << " s will be saved.\n";
                            early_stop = true;
                            break;
                        }
                        cur_time += step;
                    }
                    temperature_solver->save_state();
                    if (early_stop)
                        break;
                }
                // assert removed: record_id may be less than size-1 on early stop
            }

            /** @brief Указатель на объект временной истории. */
            const ptr<History_t> history;
            /** @brief Указатель на решатель задачи фильтрации (расходы/давление). */
            const ptr<RatesSolver_t> rates_solver;
            /** @brief Указатель на решатель задачи теплопереноса. */
            const ptr<TempSolver_t> temperature_solver;
        };

    } // EqSolver

    namespace EqSolver
    {
        /** @brief Руководство по выводу типа для SolverManager. */
        template <typename History_t, typename Solver_t>
        SolverManager(ptr<History_t>, ptr<Solver_t>) -> SolverManager<History_t, Solver_t>;
    }

} // GPN