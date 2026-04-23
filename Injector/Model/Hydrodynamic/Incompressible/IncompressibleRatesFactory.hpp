/**
 * @file IncompressibleRatesFactory.hpp
 * @brief Фабрики расходов для несжимаемого флюида.
 * @details Содержит две структуры:
 *          - @ref GPN::FaceProperties::IncompressibleRatesFactory — для радиальной фильтрации,
 *            где расход берётся непосредственно из истории (RFP);
 *          - @ref GPN::FaceProperties::HorizontalRatesFactory — для горизонтального (линейного)
 *            потока без явного расчёта давления.
 */
#pragma once
#include <algorithm>
#include <cassert>
#include <memory>
#include <limits>
#include <vector>

#include <Injector/Grids/Defines.h>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Properties/JT_FieldFactory.hpp>

#include <Injector/Model/Hydrodynamic/SomeRatesFactory.hpp>

namespace GPN
{
    namespace FaceProperties
    {
        /**
         * @brief Фабрика расходов для несжимаемого флюида в радиальной сетке.
         * @details Расход на гранях контрольных объёмов, нормальных ко второй
         *          оси, задаётся непосредственно из истории режима (RFP —
         *          reservoir flow profile), а не вычисляется через градиент давления.
         *          Теплоёмкость флюида считается постоянной.
         * @tparam Grid2D_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         * @tparam Fluid_t Тип несжимаемого флюида.
         * @tparam Hydrodynamics_t Тип объекта поля давления.
         */
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct IncompressibleRatesFactory
            : public SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
        {
            /** @brief Псевдоним базового класса. */
            using Base = SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
            using Base::fluid;
            using Base::get_history_record;
            using Base::history;
            using Base::solution;
            using Base::well;

            /**
             * @brief Конструктор фабрики расходов несжимаемого флюида.
             * @param pressure_field Разделяемый указатель на поле давления.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param well Константный разделяемый указатель на объект скважины.
             * @param history Изменяемый указатель на историю режима.
             * @param fluid Константная ссылка на объект флюида.
             */
            IncompressibleRatesFactory(
                cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const cptr<Well_t> &well,
                const cptr<History_t> history,
                const Fluid_t &fluid)
                : Base{pressure_field, grid2D_rocks, well, history, fluid}
            {
            }

            /**
             * @brief Обновляет поле потоков на следующем шаге по времени.
             * @details Расход на гранях контрольных объёмов берётся из профиля
             *          притока скважины (RFP) без вычисления через градиент давления.
             *          Теплоёмкость флюида — объёмная, постоянная.
             * @param t Текущий момент времени.
             * @param t_step Шаг до следующего момента.
             */
            void set_flow_field(
                double t, RealType t_step)
            {
                const auto &fluid_{fluid};
                const auto &rfp{well->get_RFP(history->get_current_record())};

                Base::set_flow_field(
                    t, t_step,
                    // rates setter in collector
                    [&rfp](const ptrdiff_t /*count*/, const ptrdiff_t /*col*/, const auto & /*P*/)
                    {
                        return rfp;
                    },
                    // sandface_pressure setter in well
                    [this](const auto &record, const auto &collector_pressure)
                    {
                        return this->well->get_pressure_at_sandface(record, collector_pressure);
                    },
                    // heat_capacity calculator
                    FaceProperties::HeatCapacityMultiplier /*<T1,T2>*/ {
                        [&fluid_]() { // multiier for verticle rates
                            return fluid_.volumetric_heat_capacity;
                        },
                        [&fluid_]() { // multiier for horizontal rates
                            return fluid_.volumetric_heat_capacity;
                        }});
            }
        };

        /**
         * @brief Фабрика расходов для горизонтального (линейного) потока флюида.
         * @details Используется для моделирования горизонтального закачивания
         *          без радиальной симметрии. Поле потоков строится один раз
         *          в конструкторе по заданному дебиту скважины и не изменяется
         *          при вызовах @ref set_flow_field.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @tparam Fluid_t Тип флюида.
         */
        template <typename Grid2D_t, typename Fluid_t>
        struct HorizontalRatesFactory
        {
            /**
             * @brief Конструктор фабрики горизонтального потока.
             * @details Создаёт тепловое поле потоков через
             *          FaceProperties::FlowFactory::horizontal_flow и умножает
             *          на объёмную теплоёмкость флюида.
             * @param well_rate Объёмный расход скважины.
             * @param fluid Константная ссылка на объект флюида.
             * @param grid2D Разделяемый указатель на двумерную сетку.
             * @param is_permeable Лог-индикатор проницаемых слоёв.
             */
            HorizontalRatesFactory(
                const RealType well_rate,
                const Fluid_t &fluid,
                const cptr<Grid2D_t> grid2D,
                const Logs::IsPermeable &is_permeable)
                : heat_flow_field{
                      std::make_shared<FaceProperties::HeatFlowField>(
                          FaceProperties::FlowFactory::horizontal_flow(
                              well_rate, is_permeable, *grid2D),
                          fluid.volumetric_heat_capacity)}
            {
            }

            /**
             * @brief Заглушка: поле потоков не изменяется со временем.
             * @param t     Текущий момент времени (не используется).
             * @param t_step Шаг по времени (не используется).
             */
            void set_flow_field(
                double t, RealType t_step)
            {
            }

            /**
             * @brief Возвращает тепловой поток на гранях, нормальных к первой оси
             *        (суммарный, знакопеременный).
             * @return Константная ссылка на контейнер значений на гранях.
             */
            const auto &get_heat_flow_in_axes1() const
            {
                return heat_flow_field->axes1_as_face_normal;
            }
            /**
             * @brief Возвращает тепловой поток на гранях, нормальных ко второй оси
             *        (суммарный, знакопеременный).
             * @return Константная ссылка на контейнер значений на гранях.
             */
            const auto &get_heat_flow_in_axes2() const
            {
                return heat_flow_field->axes2_as_face_normal;
            }
            /**
             * @brief Возвращает положительную часть теплового потока
             *        на гранях, нормальных к первой оси.
             * @return Константная ссылка на контейнер значений на гранях (только >= 0).
             */
            const auto &get_heat_flow_in_axes1_pos() const
            {
                return heat_flow_field->axes1_as_face_normal_pos;
            }
            /**
             * @brief Возвращает положительную часть теплового потока
             *        на гранях, нормальных ко второй оси.
             * @return Константная ссылка на контейнер значений на гранях (только >= 0).
             */
            const auto &get_heat_flow_in_axes2_pos() const
            {
                return heat_flow_field->axes2_as_face_normal_pos;
            }
            /**
             * @brief Возвращает отрицательную часть теплового потока
             *        на гранях, нормальных к первой оси.
             * @return Константная ссылка на контейнер значений на гранях (только <= 0).
             */
            const auto &get_heat_flow_in_axes1_neg() const
            {
                return heat_flow_field->axes1_as_face_normal_neg;
            }
            /**
             * @brief Возвращает отрицательную часть теплового потока
             *        на гранях, нормальных ко второй оси.
             * @return Константная ссылка на контейнер значений на гранях (только <= 0).
             */
            const auto &get_heat_flow_in_axes2_neg() const
            {
                return heat_flow_field->axes2_as_face_normal_neg;
            }

        protected:
            /** @brief Разделяемый указатель на двумерную сетку. */
            const cptr<Grid2D_t> grid2D;
            /**
             * @brief Разделяемый указатель на тепловое поле потоков,
             *        вычисленное один раз в конструкторе.
             */
            const cptr<FaceProperties::HeatFlowField> heat_flow_field;
        };
    } // FaceProperties
} // GPN
