/**
 * @file CompressibleGasTempSolverFactory.hpp
 * @brief Фабрика компонентов решателя уравнения теплопереноса для сжимаемого газа.
 * @details Предоставляет вложенные шаблонные структуры Capacity, Laplace, Convection, JT
 *          и статический метод create_solver_ptr для создания полностью неявного решателя
 *          уравнения теплопереноса с учётом сжимаемости газа и эффекта Джоуля–Томсона.
 */
#pragma once

#include <memory>
#include <cassert>
#include <type_traits>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/PhysicalField.hpp>
#include <Injector/Model/Heat/HeatSolver.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    /**
     * @brief Фабрика компонентов полностью неявного решателя уравнения теплопереноса
     *        для сжимаемого газа.
     * @details Содержит вложенные типы Capacity, Laplace, Convection, JT,
     *          а также статический метод create_solver_ptr.
     */
    struct CompressibleGasTempSolverFactory
    {
        /**
         * @brief Вычисляет поле теплоёмкости среды (газ + скелет) на контрольных объёмах.
         * @details Замороженная на значении T_n теплоёмкость, умноженная на объёмы
         *          контрольных объёмов, используется как коэффициент временного члена.
         * @tparam CollectorHeatDataFactory_t Тип фабрики тепловых свойств коллектора.
         */
        template <typename CollectorHeatDataFactory_t>
        struct Capacity
        {
            /**
             * @brief Конструктор члена теплоёмкости.
             * @param collector_heat_data_factory Фабрика тепловых свойств коллектора.
             * @param temperature Поле температуры T_n на начало шага (двумерный массив).
             * @param pressure Поле давления P_{n+1} (двумерный массив).
             */
            Capacity(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : // solid_heat_capacity{(1.0 - porosity.array()) * volumes.array() * solid_vol_heat_capacity.array()},
                  collector_heat_data_factory{collector_heat_data_factory},
                  //  gas{collector_heat_data_factory.gas},
                  temperature{temperature},
                  pressure{pressure}
            {
                assert(temperature.rows() == pressure.rows());
                assert(temperature.cols() == pressure.cols());
            }

            /** @brief Только перемещающий конструктор (копирование 2D-массивов запрещено). */
            Capacity(Capacity &&) noexcept = default;
            Capacity(const Capacity &) = delete;

            /**
             * @brief Возвращает поле T * V * (m * rho * cp_gas + (1-m) * rho * cp_solid)
             *        для начального поля T_n и давления P_{n+1}.
             * @details Коэффициенты заморожены на значениях T_n и P_{n+1}.
             * @param T Текущее приближение температуры (не используется — коэффициенты заморожены).
             * @return Поле теплоёмкости среды на контрольных объёмах.
             */
            const GridNodeValues2D operator()([[maybe_unused]] const auto &T) const
            {
                return collector_heat_data_factory.heatcapacity_field(temperature, pressure);
            }

            /**
             * @brief Возвращает поле теплоёмкости по начальным полям T_n и P_{n+1}.
             * @return Поле C(T_n, P_{n+1}) * V на контрольных объёмах.
             */
            const GridNodeValues2D init_capacity() const
            {
                return operator()(temperature);
            }

        protected:
            /** @brief Ссылка на фабрику тепловых свойств коллектора. */
            const CollectorHeatDataFactory_t &collector_heat_data_factory;
            /** @brief Поле температуры T_n на начало шага интегрирования (не изменяется). */
            const GridNodeValues2D &temperature;
            /** @brief Поле давления P_{n+1} на текущем шаге интегрирования. */
            const GridNodeValues2D &pressure;
        };

        /** @brief Интерполяция поля на грани с нормалью вдоль второй оси. */
        using FaceValueAxes2 = GPN::FaceValueAxes2;

        /** @brief Интерполяция поля на грани с нормалью вдоль первой оси. */
        using FaceValueAxes1 = GPN::FaceValueAxes1;

        /**
         * @brief Диффузионный коэффициент (теплопроводность * площадь) на гранях
         *        по одному из направлений.
         * @details Хранит интерполированные значения давления и температуры на гранях,
         *          делегирует вычисление теплопроводности фабрике тепловых свойств.
         * @tparam FaceValueAxes_t Направление нормали к граням: FaceValueAxes1 или FaceValueAxes2.
         * @tparam CollectorHeatDataFactory_t Тип фабрики тепловых свойств коллектора.
         */
        template <typename FaceValueAxes_t, typename CollectorHeatDataFactory_t>
        struct SomeLaplace : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            /**
             * @brief Конструктор диффузионного члена.
             * @param collector_heat_data_factory Фабрика тепловых свойств коллектора.
             * @param temperature Узловое поле температуры T_n.
             * @param pressure Узловое поле давления P_{n+1}.
             */
            SomeLaplace(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  collector_heat_data_factory{collector_heat_data_factory},
                  face_P{Base::face_value(pressure)},
                  face_T{Base::face_value(temperature)}
            {
            }

            /** @brief Только перемещающий конструктор (допускается также копирование). */
            SomeLaplace(SomeLaplace &&) noexcept = default;
            SomeLaplace(const SomeLaplace &) = default;

            /**
             * @brief Возвращает коэффициент теплопроводности * площадь грани в направлении FaceValueAxes_t.
             * @details Делегирует вычисление в directed_laplace_factor<Base>() фабрики коллектора.
             * @param T Текущее приближение температуры (не используется — коэффициент заморожен).
             * @return Значения на гранях контрольных объёмов.
             */
            const FaceValuesContainer operator()([[maybe_unused]] const auto &T) const
            {
                return collector_heat_data_factory.directed_laplace_factor<Base>();
            }

            /** @brief Давление, интерполированное на грани контрольных объёмов (P_{n+1}). */
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            /** @brief Температура, интерполированная на грани контрольных объёмов (T_n). */
            const FieldTD::T /*FaceValuesContainer*/ face_T;

        private:
            const CollectorHeatDataFactory_t &collector_heat_data_factory;
        };

        /**
         * @brief Агрегирует диффузионные члены по обоим направлениям сетки.
         * @details Хранит SomeLaplace для первой и второй осей координат.
         * @tparam CollectorHeatDataFactory_t Тип фабрики тепловых свойств коллектора.
         */
        template <typename CollectorHeatDataFactory_t>
        struct Laplace
        {
            /** @brief Тип диффузионного члена по первой оси (нормаль вдоль оси 1). */
            using LaplaceAxes1 = SomeLaplace<FaceValueAxes1, CollectorHeatDataFactory_t>;
            /** @brief Тип диффузионного члена по второй оси (нормаль вдоль оси 2). */
            using LaplaceAxes2 = SomeLaplace<FaceValueAxes2, CollectorHeatDataFactory_t>;

            /** @brief Диффузионный коэффициент на гранях по первой оси. */
            LaplaceAxes1 laplace_axes1;
            /** @brief Диффузионный коэффициент на гранях по второй оси. */
            LaplaceAxes2 laplace_axes2;

            /**
             * @brief Конструктор совокупного диффузионного члена.
             * @param collector_heat_data_factory Фабрика тепловых свойств коллектора.
             * @param temperature Узловое поле температуры T_n.
             * @param pressure Узловое поле давления P_{n+1}.
             */
            Laplace(
                const CollectorHeatDataFactory_t &collector_heat_data_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : laplace_axes1{
                      collector_heat_data_factory,
                      temperature, pressure},
                  laplace_axes2{
                      collector_heat_data_factory,
                      temperature, pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;
        };

        /**
         * @brief Конвективный тепловой поток на гранях контрольных объёмов по одному направлению.
         * @details Реализует донорно-ячеечную схему (upwind), разделяя потоки на положительные
         *          и отрицательные составляющие. Использует фабрику потоков RatesFactory_t
         *          для получения готовых тепловых потоков.
         * @tparam FaceValueAxes_t Направление: FaceValueAxes1 или FaceValueAxes2.
         * @tparam RatesFactory_t Тип фабрики потоков (CompressibleGasRatesFactory и т.п.).
         */
        template <typename FaceValueAxes_t, typename RatesFactory_t>
        struct SomeConvection : public FaceValueAxes_t
        {
            using Base = FaceValueAxes_t;

            /**
             * @brief Пара положительного и отрицательного тепловых потоков на гранях.
             */
            struct ConvectionFieldPair
            {
                /**
                 * @brief Конструктор пары потоков.
                 * @param pos Положительные тепловые потоки (масса идёт в направлении оси).
                 * @param neg Отрицательные тепловые потоки (масса идёт против направления оси).
                 */
                ConvectionFieldPair(auto &pos, auto &neg)
                    : pos{pos}, neg{neg}
                {
                }
                /** @brief Положительные тепловые потоки на гранях. */
                FaceValuesContainer pos;
                /** @brief Отрицательные тепловые потоки на гранях. */
                FaceValuesContainer neg;
            };

            /**
             * @brief Конструктор конвективного члена.
             * @param rates_factory Фабрика потоков массы и тепла на гранях.
             * @param temperature Узловое поле температуры T_n.
             * @param pressure Узловое поле давления P_{n+1}.
             */
            SomeConvection(
                const cptr<RatesFactory_t> rates_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : FaceValueAxes_t{},
                  rates_factory{rates_factory},
                  face_P{Base::face_value(pressure)},
                  face_T{Base::face_value(temperature)}
            {
            }

            /** @brief Только перемещающий конструктор (допускается также копирование). */
            SomeConvection(SomeConvection &&) noexcept = default;
            SomeConvection(const SomeConvection &) = default;

            /**
             * @brief Вычисляет пару тепловых потоков для произвольного поля температуры T.
             * @param T Поле температуры, интерполируемое на грани.
             * @return Пара ConvectionFieldPair с положительными и отрицательными потоками.
             */
            const ConvectionFieldPair operator()(const auto &T) const
            {
                return init_convection_impl(Base::face_value(T));
            }

            /**
             * @brief Вычисляет пару тепловых потоков по начальному полю T_n.
             * @return Пара ConvectionFieldPair с положительными и отрицательными потоками.
             */
            const ConvectionFieldPair init_convection() const
            {
                return init_convection_impl(face_T);
            }

            /**
             * @brief Возвращает положительные тепловые потоки на гранях (в направлении оси).
             * @return Константная ссылка на поле значений на гранях.
             */
            const FaceValuesContainer &face_heat_flux_pos() const
            {
                if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes1>)
                {
                    return rates_factory->get_heat_flow_in_axes1_pos();
                }
                else if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes2>)
                {
                    return rates_factory->get_heat_flow_in_axes2_pos();
                }
                else
                {
                    static_assert(false, "Wrong type in SomeConvection::face_heat_flux_pos");
                }
            }
            /**
             * @brief Возвращает отрицательные тепловые потоки на гранях (против направления оси).
             * @return Константная ссылка на поле значений на гранях.
             */
            const FaceValuesContainer &face_heat_flux_neg() const
            {
                if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes1>)
                {
                    return rates_factory->get_heat_flow_in_axes1_neg();
                }
                else if constexpr (std::is_same_v<FaceValueAxes_t, FaceValueAxes2>)
                {
                    return rates_factory->get_heat_flow_in_axes2_neg();
                }
                else
                {
                    static_assert(false, "Wrong type in SomeConvection::face_heat_flux_neg");
                }
            }
            /** @brief Давление, интерполированное на грани контрольных объёмов (P_{n+1}). */
            const FieldTD::P /*FaceValuesContainer*/ face_P;
            /** @brief Температура, интерполированная на грани контрольных объёмов (T_n). */
            const FieldTD::T /*FaceValuesContainer*/ face_T;

        private:
            /** @brief Фабрика потоков массы и тепла на гранях. */
            const cptr<RatesFactory_t> rates_factory;

            /**
             * @brief Внутренняя реализация вычисления пары тепловых потоков.
             * @param face_T Интерполированное поле температуры на гранях.
             * @return Пара ConvectionFieldPair.
             */
            const ConvectionFieldPair init_convection_impl(const auto &face_T) const
            {
                return ConvectionFieldPair{
                    face_heat_flux_pos(),
                    face_heat_flux_neg()};
            }
        };

        /**
         * @brief Агрегирует конвективные тепловые потоки по обоим направлениям сетки.
         * @tparam RatesFactory_t Тип фабрики потоков.
         */
        template <typename RatesFactory_t>
        struct Convection
        {
            /** @brief Тип конвективного члена по первой оси. */
            using ConvectionAxes1 = SomeConvection<FaceValueAxes1, RatesFactory_t>;
            /** @brief Тип конвективного члена по второй оси. */
            using ConvectionAxes2 = SomeConvection<FaceValueAxes2, RatesFactory_t>;

            /** @brief Конвективный член по первой оси. */
            const ConvectionAxes1 convection_axes1;
            /** @brief Конвективный член по второй оси. */
            const ConvectionAxes2 convection_axes2;

            /**
             * @brief Конструктор совокупного конвективного члена.
             * @param rates_factory Фабрика потоков массы и тепла.
             * @param temperature Узловое поле температуры T_n.
             * @param pressure Узловое поле давления P_{n+1}.
             */
            Convection(
                const cptr<RatesFactory_t> rates_factory,
                const GridNodeValues2D &temperature,
                const GridNodeValues2D &pressure)
                : convection_axes1{
                      rates_factory,
                      temperature, pressure},
                  convection_axes2{
                      rates_factory,
                      temperature, pressure}
            {
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Convection(Convection &&) noexcept = default;
            Convection(const Convection &) = default;
        };

        /**
         * @brief Член правой части, описывающий эффект Джоуля–Томсона.
         * @details Суммирует пространственный вклад (не зависящий от шага времени)
         *          и временной вклад, делённый на текущий шаг tau.
         * @tparam FlowFactory_t Тип фабрики потоков, предоставляющей JT-вклады.
         */
        template <typename FlowFactory_t>
        struct JT
        {
            /**
             * @brief Конструктор члена Джоуля–Томсона.
             * @param rates_factory Фабрика потоков с методами get_spatial/temporal_JT_contribution.
             * @param rows Число строк сетки (не используется напрямую, зарезервировано).
             * @param cols Число столбцов сетки (не используется напрямую, зарезервировано).
             */
            JT(const cptr<FlowFactory_t> &rates_factory,
               const ptrdiff_t rows, const ptrdiff_t cols)
                : rates_factory{rates_factory},
                  _values{} {}

            /**
             * @brief Вычисляет и сохраняет поле вклада Джоуля–Томсона для шага @p tau.
             * @details _values = JT_spatial + JT_temporal / tau.
             * @param tau Текущий шаг времени интегрирования.
             */
            void init(const RealType tau)
            {
                _values = (rates_factory->get_spatial_JT_contribution().array()
                         + rates_factory->get_temporal_JT_contribution().array() / tau)
                              .matrix();
            }

            /**
             * @brief Возвращает вычисленное поле вклада Джоуля–Томсона.
             * @return Константная ссылка на двумерный массив значений.
             */
            const GridNodeValues2D &values() const { return _values; }

        private:
            /** @brief Фабрика потоков для вычисления вклада Джоуля–Томсона. */
            const cptr<FlowFactory_t> rates_factory;
            /** @brief Поле вклада Джоуля–Томсона, обновляемое при каждом вызове init(). */
            GridNodeValues2D _values;
        };

        /**
         * @brief Создаёт полностью неявный решатель уравнения теплопереноса.
         * @details Конструирует все нелинейные члены (теплоёмкость, теплопроводность,
         *          конвекция, Джоуль–Томсон) и возвращает unique_ptr на решатель.
         * @tparam Gas_t Тип флюида.
         * @tparam TemperatureField_t Тип менеджера поля температуры (Heat::TemperatureField).
         * @tparam FluidRatesFactory_t Тип фабрики потоков (CompressibleGasRatesFactory и т.п.).
         * @tparam CollectorHeatDataFactory_t Тип фабрики тепловых свойств коллектора.
         * @tparam BC_t Тип граничных условий (HeatBC).
         * @tparam Grid2D_t Тип двумерной сетки.
         * @param gas Флюид в пористой среде.
         * @param temperature_field Агрегат поля температуры (источник T и P).
         * @param rates_factory Фабрика потоков для конвективного члена и Джоуля–Томсона.
         * @param collector_heat_data_factory Фабрика тепловых свойств коллектора.
         * @param bc Граничные условия задачи теплопереноса.
         * @param cur_time Текущий момент времени.
         * @param grid2D Двумерная сетка расчётной области.
         * @return unique_ptr на сконструированный FullImplicitSolver.
         */
        template <
            typename Gas_t,
            typename TemperatureField_t,
            typename FluidRatesFactory_t,
            typename CollectorHeatDataFactory_t,
            typename BC_t,
            typename Grid2D_t>
        static auto create_solver_ptr(
            const Gas_t &gas,
            const TemperatureField_t /*Heat::TemperatureField*/ &temperature_field,
            const FluidRatesFactory_t & /*GasFaceProperties::CompressibleGasRatesFactory*/
                rates_factory,
            const CollectorHeatDataFactory_t &collector_heat_data_factory,
            const BC_t &bc,
            const RealType cur_time,
            const cptr<Grid2D_t> grid2D)
        {
            using Solver_t = typename TemperatureField_t::Solver_t;
            using JT_t = typename TemperatureField_t::JT_t;

            const auto &temperature{temperature_field.get_temperature()};
            const auto &pressure{temperature_field.get_pressure()};
            const ptrdiff_t rows{temperature.rows()};
            const ptrdiff_t cols{temperature.cols()};

            JT_t jt_factor = [&]() -> JT_t {
                if constexpr (std::is_same_v<JT_t, GPN::EqSolver::EmptyJT>)
                    return JT_t{rows, cols};
                else
                    return JT_t{rates_factory, rows, cols};
            }();

            return std::make_unique<Solver_t>(
                Capacity{
                    collector_heat_data_factory,
                    temperature,
                    pressure},
                Laplace{
                    collector_heat_data_factory,
                    temperature,
                    pressure},
                Convection{
                    rates_factory,
                    temperature,
                    pressure},
                std::move(jt_factor),
                grid2D,
                temperature,
                bc, cur_time);
        }
    };
} // GPN