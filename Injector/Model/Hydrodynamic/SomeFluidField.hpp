/**
 * @file SomeFluidField.hpp
 * @brief Базовый шаблонный класс поля флюида в коллекторе.
 * @details Хранит ссылки на поле давления, поле температуры, параметры
 *          коллектора (проницаемость, пористость, флаг проницаемости),
 *          а также предоставляет методы доступа к текущему и предыдущему
 *          полям давления и их разности.
 */
#pragma once

#include <cassert>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        /**
         * @brief Базовый шаблонный класс, инкапсулирующий поле флюида
         *        в пористой среде на двумерной сетке.
         * @details Хранит ссылки на общее поле давления (для всей области,
         *          включая скважину и коллектор) и поле температуры. Обеспечивает
         *          доступ к текущему и предыдущему давлению, а также вычисляет
         *          приращение давления за шаг.
         * @tparam CollectorDataFactory_t Шаблонная фабрика данных коллектора
         *         (двухпараметровая, принимает тип флюида и тип сетки).
         * @tparam Grid2D_Rocks_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Fluid_t Тип флюида.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         */
        template <
            template<typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct SomeFluidField
        {
            /** @brief Тип исходной двумерной сетки. */
            using Grid2D_t = typename Grid2D_Rocks_t::OriginalGrid;
            /** @brief Тип координаты по первой оси (без cv-квалификаторов). */
            using Axes1 = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;

            /**
             * @brief Конструктор поля флюида.
             * @param start_time Начальный момент времени интегрирования.
             * @param collector_data_factory Фабрика данных коллектора (флюид,
             *        проницаемость, пористость, флаг проницаемости и т.д.).
             * @param well Объект скважины.
             * @param history Разделяемый указатель на историю режима работы.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param overall_temperature Поле температуры по всей расчётной
             *        области (включая скважину), константная ссылка.
             * @param overall_pressure Поле давления по всей расчётной области,
             *        изменяемая ссылка (обновляется солвером).
             */
            SomeFluidField(
                const RealType start_time,
                const CollectorDataFactory_t<Fluid_t, Grid2D_Rocks_t> &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : fluid{collector_data_factory.fluid()},
                  // initialize reference
                  P{overall_pressure},
                  // copy value
                  P_prev{overall_pressure},
                  // initialize const reference
                  overall_temperature{overall_temperature},
                  collector_temperature{grid2D_rocks->map(overall_temperature)},
                  collector_pressure{grid2D_rocks->map(overall_pressure)},
                  permeability{collector_data_factory.permeability_log()},
                  porosity{collector_data_factory.porosity_log()},
                  is_permeable{collector_data_factory.is_permeable_log()},
                  well{well},
                  grid2D_rocks{grid2D_rocks},
                  grid2D{grid2D_rocks->grid2D},
                  history{history},
                  current_time{start_time},
                  collector_data_factory{collector_data_factory}
            {
            }

            /**
             * @brief Возвращает текущее поле давления по всей расчётной области.
             * @return Константная ссылка на двумерный массив давлений.
             */
            const GridNodeValues2D &current_pressure() const
            {
                return P;
            }
            /**
             * @brief Возвращает текущее поле температуры по всей расчётной области.
             * @return Константная ссылка на двумерный массив температур.
             */
            const GridNodeValues2D &current_temperature() const
            {
                return overall_temperature;
            }
            /**
             * @brief Возвращает поле давления на предыдущем шаге по времени.
             * @return Константная ссылка на двумерный массив давлений предыдущего шага.
             */
            const GridNodeValues2D &previous_pressure() const
            {
                return P_prev;
            }
            /**
             * @brief Возвращает поле давления на предыдущем шаге, ограниченное
             *        областью коллектора (без скважинных узлов).
             * @return Двумерный массив давлений коллектора на предыдущем шаге (по значению).
             */
            const GridNodeValues2D previous_collector_pressure() const
            {
                return grid2D_rocks->map(P_prev);
            }
            /**
             * @brief Возвращает текущее поле давления в области коллектора
             *        в виде отображения (без копирования данных).
             * @return Константное отображение двумерного массива давлений коллектора.
             */
            const cMapGridNodeValues2D current_collector_pressure() const
            {
                return grid2D_rocks->map(P);
            }
            /**
             * @brief Вычисляет разность давлений между текущим и предыдущим шагами.
             * @return Двумерный массив приращений давления (P - P_prev).
             */
            const GridNodeValues2D delta_pressure() const
            {
                assert(P.cols() == P_prev.cols());
                assert(P.rows() == P_prev.rows());
                return P - P_prev;
            }

        public:
            /** @brief Ссылка на фабрику данных коллектора. */
            const CollectorDataFactory_t<Fluid_t, Grid2D_Rocks_t> &collector_data_factory;
            /** @brief Ссылка на объект флюида. */
            const Fluid_t &fluid;
            /** @brief Ссылка на объект скважины. */
            const Well_t &well;
            /** @brief Разделяемый указатель на сетку с параметрами горных пород. */
            const cptr<Grid2D_Rocks_t> grid2D_rocks;
            /** @brief Разделяемый указатель на исходную двумерную сетку (без разреза). */
            const cptr<Grid2D_t> grid2D;
            /** @brief Разделяемый указатель на историю режима работы скважины. */
            const cptr<History_t> history;
            /** @brief Ссылка на лог проницаемости (значения по слоям). */
            const Logs::Permeability &permeability;
            /** @brief Ссылка на лог-индикатор проницаемых слоёв (0 — непроницаемый, 1 — проницаемый). */
            const Logs::IsPermeable &is_permeable;
            /** @brief Ссылка на лог пористости (значения по слоям). */
            const Logs::Porosity &porosity;

        protected:
            /** @brief Константная ссылка на поле температуры по всей расчётной области. */
            const GridNodeValues2D &overall_temperature;
            /**
             * @brief Отображения поля температуры и давления на область коллектора
             *        (без скважинных столбцов).
             */
            const cMapGridNodeValues2D collector_temperature, collector_pressure;
            /** @brief Изменяемая ссылка на поле давления по всей расчётной области. */
            GridNodeValues2D &P;
            /** @brief Поле давления на предыдущем шаге по времени (хранится по значению). */
            GridNodeValues2D P_prev;
            /** @brief Текущий момент времени (накапливается в процессе интегрирования). */
            RealType current_time;

            /**
             * @brief Обновляет текущий момент времени после выполнения шага интегрирования.
             * @details Прибавляет @p time_step к @ref current_time. Проверяет, что
             *          шаг не превышает допустимый шаг из записи истории.
             * @tparam HistoryRecord_t Тип записи истории режима (содержит поле time_step).
             * @param time_step Фактически выполненный шаг по времени.
             * @param history_record Запись истории для текущего интервала.
             */
            template<typename HistoryRecord_t>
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