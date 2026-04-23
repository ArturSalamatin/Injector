/**
 * @file History.hpp
 * @brief История работы нагнетательной скважины.
 *
 * Содержит:
 * - Logs::InjectorRate — расход закачки по временным шагам;
 * - Logs::InjectorTemperature — температура нагнетаемого флюида;
 * - Logs::BottomholePressure — забойное давление;
 * - Logs::SurfacePressure — устьевое давление;
 * - History — последовательность записей о режимах работы скважины;
 * - HistoryFactory — фабрика объектов History для различных режимов закачки.
 */

#pragma once
#include <numeric>
#include <limits>
#include <cassert>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Properties/Logs.hpp>
#include <Injector/History/TemporalGrid.hpp>
#include <Injector/History/InjectorRegimes.hpp>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Расход закачки флюида по временным шагам.
         *
         * @details Тонкая обёртка над StepPropertyGrid.
         * Предполагается, что значения расхода неотрицательны (скважина — нагнетательная).
         */
        struct InjectorRate
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор из временного профиля расхода.
             * @param rates Профиль расхода по временным шагам.
             */
            InjectorRate(
                const StepPropertyGrid &rates)
                : StepPropertyGrid{rates}
            {
            }
        };

        /**
         * @brief Температура нагнетаемого флюида по временным шагам.
         *
         * @details Значения температуры должны быть неотрицательными (в абсолютной шкале).
         * Нарушение проверяется через AssertNonNegative.
         */
        struct InjectorTemperature
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из временного профиля температуры.
             * @param temps Профиль температуры по временным шагам.
             */
            InjectorTemperature(
                const StepPropertyGrid &temps)
                : StepPropertyGrid{temps},
                  AssertNonNegative{temps}
            {
            }
        };

        /**
         * @brief Забойное давление по временным шагам.
         *
         * @details Используется в режиме FixedBottomHolePressure.
         * Значения давления должны быть неотрицательными.
         */
        struct BottomholePressure
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из временного профиля забойного давления.
             * @param pressure Профиль давления по временным шагам.
             */
            BottomholePressure(
                const StepPropertyGrid &pressure)
                : StepPropertyGrid{pressure},
                  AssertNonNegative{pressure}
            {
            }
        };

        /**
         * @brief Устьевое давление по временным шагам (P_top).
         *
         * @details Используется в режиме FixedSurfacePressure.
         * Давление задаётся на устье скважины.
         */
        struct SurfacePressure
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор из временного профиля устьевого давления.
             * @param pressure Профиль давления по временным шагам.
             */
            SurfacePressure(
                const StepPropertyGrid &pressure)
                : StepPropertyGrid{pressure}
            {
            }
        };
    } // Logs

    /**
     * @brief История режимов работы нагнетательной скважины.
     *
     * @details Хранит временные профили расхода, давления и температуры,
     * а также режим работы для каждого временного шага.
     * Поддерживает последовательный обход шагов через методы reset()/advance().
     *
     * Для каждого временного шага ровно одна из величин — расход или давление — является
     * заданной (не NaN); вторая вычисляется в ходе моделирования.
     */
    struct History
    {
        /**
         * @brief Базовый тип для именованных скалярных параметров записи истории.
         *
         * @details Обеспечивает единый интерфейс для всех скалярных параметров
         * (давление, расход, длительность шага, начальный момент времени).
         */
        struct SomeProperty
        {
            operator RealType() const { return value; } ///< Неявное преобразование к вещественному числу.
            RealType value;                             ///< Значение параметра.
        };

        /** @brief Именованный тип для давления в записи истории. */
        struct Pressure : public SomeProperty {};

        /** @brief Именованный тип для расхода в записи истории. */
        struct Rate : public SomeProperty {};

        /** @brief Именованный тип для длительности временного шага. */
        struct TimeStep : public SomeProperty {};

        /** @brief Именованный тип для момента начала временного шага. */
        struct StartTime : public SomeProperty {};

        /**
         * @brief Запись об одном временном шаге истории закачки.
         *
         * @details Хранит все параметры одного временного интервала:
         * режим работы, давление или расход (в зависимости от режима),
         * начало и конец шага, средний момент времени.
         *
         * Инвариант: в режиме FixedRate — rate задан, pressure = NaN;
         * в режимах FixedBottomHolePressure/FixedSurfacePressure — pressure задан, rate = NaN.
         */
        struct Record
        {
            /**
             * @brief Конструктор записи временного шага.
             *
             * @param pressure   Давление (NaN, если режим — FixedRate).
             * @param rate       Расход (NaN, если режим — фиксированного давления).
             * @param type       Режим работы скважины на данном шаге.
             * @param start_time Момент начала шага.
             * @param time_step  Длительность шага.
             */
            Record(
                const Pressure pressure,
                const Rate rate,
                const InjectorRegimes::Type type,
                const StartTime start_time,
                const TimeStep time_step)
                : pressure{pressure}, rate{rate}, type{type},
                  start_time{start_time}, time_step{time_step},
                  end_time{start_time + time_step},
                  mid_time{start_time + time_step / 2.0}
            {
                assert(
                    ((type == InjectorRegimes::Type::FixedRate) && (!std::isnan(rate) && std::isnan(pressure))) ||
                    ((type == InjectorRegimes::Type::FixedBottomHolePressure) && (std::isnan(rate) && !std::isnan(pressure))) ||
                    ((type == InjectorRegimes::Type::FixedSurfacePressure) && (std::isnan(rate) && !std::isnan(pressure))));
            }

            const RealType rate;                    ///< Расход закачки (NaN в режимах фиксированного давления).
            const RealType pressure;                ///< Давление (NaN в режиме FixedRate).
            const InjectorRegimes::Type type;       ///< Режим работы скважины.
            const RealType start_time;              ///< Момент начала временного шага.
            const RealType time_step;               ///< Длительность временного шага.
            const RealType end_time;                ///< Момент окончания временного шага.
            const RealType mid_time;                ///< Средний момент времени внутри шага.
        };

        /**
         * @brief Конструктор истории закачки.
         *
         * @details Проверяет согласованность режимов и профилей:
         * в режиме FixedRate расход задан, давление — NaN;
         * в режимах фиксированного давления — наоборот.
         *
         * @param rates      Профиль расхода закачки по временным шагам.
         * @param pressures  Профиль устьевого давления по временным шагам.
         * @param temps      Профиль температуры нагнетаемого флюида.
         * @param regimes    Вектор режимов работы для каждого шага.
         * @param z_ref      Глубина отсчёта давления (референтная отметка), м.
         * @param start_time Начальный момент времени (по умолчанию 0).
         */
        History(const Logs::InjectorRate &rates,
                const Logs::SurfacePressure &pressures,
                const Logs::InjectorTemperature &temps,
                const std::vector<InjectorRegimes::Type> &regimes,
                const RealType z_ref,
                const RealType start_time = 0.0)
            : rates{rates},
              pressures{pressures},
              temps{temps},
              time_steps{rates.grid.dual_steps},
              time_moments{set_time_moments(rates.grid.dual_steps, start_time)},
              regimes{regimes},
              pos{-1ll},
              start_time{start_time},
              z_ref{z_ref}
        {
            assert(rates.size() == time_steps.size());
            assert(pressures.size() == time_steps.size());
            assert(temps.size() == time_steps.size());
            assert(regimes.size() == time_steps.size());

            for (auto i{0ll}; i < rates.size(); ++i)
            {
                if (regimes[i] == InjectorRegimes::FixedBottomHolePressure)
                {
                    assert(std::isnan(rates.log_vals(i)));
                }
                else if (regimes[i] == InjectorRegimes::FixedSurfacePressure)
                {
                    assert(std::isnan(rates.log_vals(i)));
                }
                else if (regimes[i] == InjectorRegimes::FixedRate)
                {
                    assert(std::isnan(pressures.log_vals(i)));
                }
                else
                    assert(false && "Wrong injector regime!");
            }
        }

        /**
         * @brief Сбрасывает текущую позицию в истории на начало (перед первым шагом).
         */
        void reset()
        {
            pos = -1ll;
        }

        /**
         * @brief Переходит к следующему временному шагу истории.
         */
        void advance()
        {
            ++pos;
        }

        /**
         * @brief Возвращает общее количество временных шагов в истории.
         * @return Число временных шагов.
         */
        const auto size() const
        {
            return rates.size();
        }

        /**
         * @brief Возвращает индекс текущего временного шага.
         * @return Индекс текущего шага (-1 до первого вызова advance()).
         */
        const auto record_id() const
        {
            return pos;
        }

        /**
         * @brief Возвращает режим работы скважины на текущем временном шаге.
         * @return Тип режима (FixedRate, FixedBottomHolePressure или FixedSurfacePressure).
         */
        const auto regime() const
        {
            assert(pos >= 0ll);
            assert(pos < (ptrdiff_t)size());
            return regimes[pos];
        }

        /**
         * @brief Возвращает температуру нагнетаемого флюида на текущем шаге.
         * @return Температура нагнетаемого флюида, К.
         */
        const auto temperature() const
        {
            assert(pos >= 0ll);
            assert(pos < (ptrdiff_t)size());
            return temps(pos);
        }

        /**
         * @brief Возвращает заданное давление на текущем шаге.
         *
         * @details Допустимо только в режимах FixedBottomHolePressure и FixedSurfacePressure.
         *
         * @return Давление на текущем шаге, Па.
         */
        const auto pressure() const
        {
            assert(pos >= 0ll);
            assert(pos < (ptrdiff_t)size());
            assert(regime() == InjectorRegimes::Type::FixedBottomHolePressure ||
                   regime() == InjectorRegimes::Type::FixedSurfacePressure);
            return pressures(pos);
        }

        /**
         * @brief Возвращает заданный расход закачки на текущем шаге.
         *
         * @details Допустимо только в режиме FixedRate.
         *
         * @return Расход закачки на текущем шаге, м³/с.
         */
        const auto rate() const
        {
            assert(pos >= 0ll);
            assert(pos < (ptrdiff_t)size());
            assert(regime() == InjectorRegimes::Type::FixedRate);
            return rates(pos);
        }

        /**
         * @brief Возвращает запись истории для произвольного временного шага.
         * @param idx Индекс временного шага (0 ≤ idx < size()).
         * @return Объект Record с параметрами заданного шага.
         */
        const auto get_record(auto idx) const
        {
            assert(idx >= 0ll);
            assert(idx < (ptrdiff_t)size());
            return Record{
                Pressure{pressures(idx)},
                Rate{rates(idx)},
                regimes[idx],
                StartTime{time_moments[idx]},
                TimeStep{time_steps(idx)}};
        }

        /**
         * @brief Возвращает запись истории для текущего временного шага.
         * @return Объект Record с параметрами текущего шага.
         */
        const auto get_current_record() const
        {
            assert(pos >= 0ll);
            assert(pos < (ptrdiff_t)size());
            return get_record(pos);
        }

        const Logs::InjectorRate rates;                    ///< Профиль расхода закачки.
        const Logs::SurfacePressure pressures;             ///< Профиль устьевого давления.
        const std::vector<InjectorRegimes::Type> regimes;  ///< Режимы работы скважины по шагам.
        const Logs::InjectorTemperature temps;             ///< Профиль температуры нагнетаемого флюида.
        const DualStepsContainer time_steps;               ///< Длительности временных шагов.
        const std::vector<double> time_moments;            ///< Моменты времени начала каждого шага.
        const RealType start_time;                         ///< Начальный момент времени.
        const RealType z_ref;                              ///< Референтная глубина для пересчёта давления, м.

    private:
        ptrdiff_t pos; ///< Индекс текущего временного шага (-1 — до начала).

        /**
         * @brief Вычисляет моменты времени начала каждого шага через кумулятивное суммирование.
         *
         * @param time_steps Длительности временных шагов.
         * @param start_time Начальный момент времени.
         * @return Вектор моментов времени размером (time_steps.size() + 1).
         */
        std::vector<double> set_time_moments(
            const DualStepsContainer &time_steps, const RealType start_time)
        {
            std::vector<double> time_moments(time_steps.size() + 1ll, start_time);
            std::partial_sum(
                time_steps.cbegin(),
                time_steps.cend(),
                time_moments.begin() + 1ull);
            return time_moments;
        }
    };

    /**
     * @brief Фабрика объектов History для различных режимов работы скважины.
     *
     * @details Упрощает создание объектов History, автоматически заполняя
     * NaN-значениями ту величину (расход или давление), которая не задана
     * в данном режиме работы.
     */
    struct HistoryFactory
    {
        /**
         * @brief Создаёт историю закачки в режиме фиксированного расхода.
         *
         * @details Давление для каждого шага задаётся как NaN и вычисляется
         * в ходе моделирования.
         *
         * @param time_steps Вектор длительностей временных шагов.
         * @param rates      Вектор расходов закачки для каждого шага.
         * @param temps      Вектор температур нагнетаемого флюида.
         * @param z_ref      Референтная глубина для пересчёта давления, м.
         * @return Объект History в режиме FixedRate.
         */
        static auto createFixedRate(
            const auto &time_steps,
            const auto &rates,
            const auto &temps,
            const RealType z_ref)
        {
            const std::vector<InjectorRegimes::Type> regimes(
                rates.size(),
                InjectorRegimes::FixedRate);

            const std::vector<RealType> p(rates.size(),
                                          std::numeric_limits<double>::quiet_NaN());

            const auto time{Grids::TemporalGridDual{
                Grids::GridDualStencils{
                    DualStepsContainer{time_steps}},
                CoordinateTypes::Time{}}};
            return History{
                Logs::InjectorRate{Logs::StepPropertyGrid{
                    rates, time}},
                Logs::SurfacePressure{Logs::StepPropertyGrid{
                    p, time}},
                Logs::InjectorTemperature{Logs::StepPropertyGrid{
                    temps, time}},
                regimes,
                z_ref};
        }

        /**
         * @brief Создаёт историю закачки в режиме фиксированного устьевого давления.
         *
         * @details Расход для каждого шага задаётся как NaN и вычисляется
         * в ходе моделирования.
         *
         * @param time_steps Вектор длительностей временных шагов.
         * @param pressure   Вектор устьевых давлений для каждого шага, Па.
         * @param temps      Вектор температур нагнетаемого флюида.
         * @param z_ref      Референтная глубина для пересчёта давления, м.
         * @return Объект History в режиме FixedSurfacePressure.
         */
        static auto createFixedSurfacePressure(
            const auto &time_steps,
            const auto &pressure,
            const auto &temps,
            const RealType z_ref)
        {
            const std::vector<InjectorRegimes::Type> regimes(
                pressure.size(),
                InjectorRegimes::FixedSurfacePressure);

            const std::vector<RealType> q(pressure.size(),
                                          std::numeric_limits<double>::quiet_NaN());

            const auto time{Grids::TemporalGridDual{
                Grids::GridDualStencils{
                    DualStepsContainer{time_steps}},
                CoordinateTypes::Time{}}};
            return History{
                Logs::InjectorRate{Logs::StepPropertyGrid{
                    q, time}},
                Logs::SurfacePressure{Logs::StepPropertyGrid{
                    pressure, time}},
                Logs::InjectorTemperature{Logs::StepPropertyGrid{
                    temps, time}},
                regimes,
                z_ref};
        }

        /**
         * @brief Создаёт историю закачки в режиме фиксированного забойного давления.
         *
         * @details Расход для каждого шага задаётся как NaN и вычисляется
         * в ходе моделирования.
         *
         * @param time_steps Вектор длительностей временных шагов.
         * @param pressure   Вектор забойных давлений для каждого шага, Па.
         * @param temps      Вектор температур нагнетаемого флюида.
         * @param z_ref      Референтная глубина для пересчёта давления, м.
         * @return Объект History в режиме FixedBottomHolePressure.
         */
        static auto createFixedPressure(
            const auto &time_steps,
            const auto &pressure,
            const auto &temps,
            const RealType z_ref)
        {
            const std::vector<InjectorRegimes::Type> regimes(
                pressure.size(),
                InjectorRegimes::FixedBottomHolePressure);

            const std::vector<RealType> q(pressure.size(),
                                          std::numeric_limits<double>::quiet_NaN());

            const auto time{Grids::TemporalGridDual{
                Grids::GridDualStencils{
                    DualStepsContainer{time_steps}},
                CoordinateTypes::Time{}}};
            return History{
                Logs::InjectorRate{Logs::StepPropertyGrid{
                    q, time}},
                Logs::SurfacePressure{Logs::StepPropertyGrid{
                    pressure, time}},
                Logs::InjectorTemperature{Logs::StepPropertyGrid{
                    temps, time}},
                regimes,
                z_ref};
        }
    };
} // GPN
