/**
 * @file Factory.hpp
 * @brief Фабрика генерации тестовых (синтетических) данных каротажа для гидродинамических и тепловых моделей.
 * @details Содержит структуру RawDataFactory с набором статических методов, генерирующих
 *          логарифмические кривые (каротажные данные) для заданной сопряжённой сетки.
 *          Используется преимущественно в тестах и демонстрационных сценариях.
 */
#pragma once

#include <vector>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Генератор синтетических каротажных данных для различных физических свойств пласта.
         * @details Все методы принимают сопряжённые узлы сетки и возвращают контейнер значений
         *          по количеству контрольных объёмов (dual_size - 1). Значения чередуются между
         *          двумя уровнями в зависимости от чётности индекса слоя.
         */
        struct RawDataFactory
        {
            //        using Grid_t = Grids::AxesGrid<CoordinateTypes::Z>;
#pragma region HYDRODYNAMIC-LOGS

            /**
             * @brief Генерирует однородный (константный) индикатор проницаемости слоёв.
             * @param val Значение индикатора для всех контрольных объёмов.
             * @param dual_stencils Сопряжённые узлы сетки; размер контейнера определяет число контрольных объёмов.
             * @return Контейнер значений индикатора проницаемости.
             */
            static auto generate_is_permeable_const(
                RealType val,
                const auto &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals{LogValuesContainer::Constant(size, val)};
                return vals;
            }

            /**
             * @brief Генерирует знакопеременный индикатор проницаемости слоёв.
             * @details Нечётные слои (id % 2 == 1) получают значение 0.0 (непроницаемые),
             *          чётные — 1.0 (проницаемые).
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений индикатора проницаемости.
             */
            static auto generate_is_permeable(
                const auto &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 0.0 : 1.0;
                return vals;
            }

            /**
             * @brief Генерирует пористость по каждому контрольному объёму.
             * @details Нечётные слои получают пористость 0.2, чётные — 0.5.
             *          Значение умножается на индикатор проницаемости (ноль для непроницаемых слоёв).
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @return Контейнер значений пористости.
             */
            static auto generate_porosity(
                const auto &dual_stencils,
                const auto &is_permeable)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                {
                    vals[id] = (id % 2 == 1) ? 0.2 : 0.5;
                    vals[id] *= is_permeable[id];
                }
                return vals;
            }

            /**
             * @brief Генерирует абсолютную проницаемость по каждому контрольному объёму.
             * @details Нечётные слои получают 500 мД, чётные — 300 мД.
             *          Значение умножается на индикатор проницаемости.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @return Контейнер значений проницаемости.
             */
            static auto generate_permeability(
                const auto &dual_stencils,
                const auto &is_permeable)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                {
                    vals[id] = (id % 2 == 1) ? 500 : 300;
                    vals[id] *= is_permeable[id];
                }
                return vals;
            }

            /**
             * @brief Генерирует сжимаемость среды по каждому контрольному объёму.
             * @details Нечётные слои получают 1e-8 Па⁻¹, чётные — 2e-8 Па⁻¹.
             *          Значение умножается на индикатор проницаемости.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @return Контейнер значений сжимаемости среды.
             */
            static auto generate_medium_compressibility(
                const auto &dual_stencils,
                const auto &is_permeable)
            {
                constexpr RealType BarToPa = 1e5;
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                {
                    vals[id] = (id % 2 == 1) ? 1e-8 : 2e-8;
                    vals[id] *= is_permeable[id];
                }
                return vals;
            }

            /**
             * @brief Генерирует пластовое (внешнее) давление по каждому контрольному объёму.
             * @details Нечётные слои получают 130 бар, чётные — 150 бар (в Па).
             *          Значение умножается на индикатор проницаемости.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @return Контейнер значений внешнего давления в Па.
             */
            static auto generate_ext_pressure(
                const auto &dual_stencils,
                const auto &is_permeable)
            {
                constexpr RealType BarToPa = 1e5;
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                {
                    vals[id] = (id % 2 == 1) ? 130 : 150;
                    vals[id] *= is_permeable[id] * BarToPa;
                }
                return vals;
            }

            /**
             * @brief Генерирует скин-фактор по каждому контрольному объёму.
             * @details Все слои получают скин-фактор 0.0; умножается на индикатор проницаемости.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @return Контейнер значений скин-фактора.
             */
            static auto generate_skin(
                const auto &dual_stencils,
                const auto &is_permeable)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                {
                    vals[id] = 0.0;
                    vals[id] *= is_permeable[id];
                }
                return vals;
            }
#pragma endregion
#pragma region HEAT-LOGS
            /**
             * @brief Генерирует плотность твёрдой фазы по каждому контрольному объёму.
             * @details Нечётные слои получают 800 кг/м³, чётные — 1000 кг/м³.
             * @tparam Container_t Тип контейнера сопряжённых узлов сетки.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений плотности твёрдой фазы.
             */
            template <typename Container_t>
            static auto generate_solid_density(
                const Container_t &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 800.0 : 1000.0;
                return vals;
            }

            /**
             * @brief Генерирует удельную теплоёмкость твёрдой фазы по каждому контрольному объёму.
             * @details Нечётные слои получают 0.7 кДж/(кг·К), чётные — 0.9 кДж/(кг·К).
             * @tparam Container_t Тип контейнера сопряжённых узлов сетки.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений удельной теплоёмкости твёрдой фазы.
             */
            template <typename Container_t>
            static auto generate_solid_specific_heatcapacity(
                const Container_t &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 0.7 : 0.9;
                return vals;
            }

            /**
             * @brief Генерирует теплопроводность по каждому контрольному объёму.
             * @details Нечётные слои получают 200 Вт/(м·К), чётные — 1000 Вт/(м·К).
             * @tparam Container_t Тип контейнера сопряжённых узлов сетки.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений теплопроводности.
             */
            template <typename Container_t>
            static auto generate_conductivity(
                const Container_t &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 200 : 1000;
                return vals;
            }
#pragma endregion

            /**
             * @brief Генерирует дебиты флюида по каждому контрольному объёму.
             * @details Нечётные слои получают 50.0 м³/сут, чётные — 10.0 м³/сут.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений дебитов.
             */
            static auto generate_rates(
                const auto &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 50.0 : 10.0;
                return vals;
            }

            /**
             * @brief Генерирует постоянное давление (30 атм в Па) для всех контрольных объёмов.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений давления в Па.
             */
            static auto generate_pressures(
                const auto &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (30/*atm*/)*1e5/*Pa*/;
                return vals;
            }

            /**
             * @brief Генерирует температуры по каждому контрольному объёму.
             * @details Нечётные слои получают 293 К, чётные — 273 К.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @return Контейнер значений температуры в Кельвинах.
             */
            static auto generate_temperatures(
                const auto &dual_stencils)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = (id % 2 == 1) ? 293.0 : 273.0;
                return vals;
            }

            /**
             * @brief Генерирует температуры с периодическим шаблоном из внешних данных.
             * @param dual_stencils Сопряжённые узлы сетки.
             * @param periodic_data Массив периодических значений температуры; индекс берётся по модулю его размера.
             * @return Контейнер значений температуры в Кельвинах.
             */
            static auto generate_temperatures_periodic(
                const auto &dual_stencils,
                const auto &periodic_data)
            {
                auto size{dual_stencils.size() - 1};
                LogValuesContainer vals(size);

                for (auto id{size - size}; id < size; ++id)
                    vals[id] = periodic_data[id % periodic_data.size()];
                return vals;
            }

            /**
             * @brief Генерирует равномерно распределённые узлы геотермы.
             * @param begin Начальная глубина (или координата Z) диапазона геотермы.
             * @param end Конечная глубина диапазона геотермы.
             * @param amount Количество узлов геотермы.
             * @return Контейнер координат узлов геотермы.
             */
            static auto generate_geotherma_nodes(
                const RealType begin,
                const RealType end,
                const ptrdiff_t amount)
            {
                LogValuesContainer out(amount);
                const RealType step{(end - begin) / (amount - 1ll)};

                for (auto id{0ll}; id < amount; ++id)
                    out[id] = begin + id * step;
                return out;
            }

            /**
             * @brief Генерирует значения геотермы по линейному закону.
             * @param nodes Координаты узлов, для которых вычисляются значения.
             * @param ref_node Опорная координата, в которой задана опорная температура.
             * @param ref_val Опорное значение температуры в точке ref_node.
             * @param slope Градиент геотермы (температура на единицу координаты).
             * @return Контейнер значений температуры геотермы в заданных узлах.
             */
            static auto generate_geotherma_vals_linear(
                const auto &nodes,
                const RealType ref_node,
                const RealType ref_val,
                const RealType slope)
            {
                LogValuesContainer out(nodes.size());

                for (auto id{0ull}; id < nodes.size(); ++id)
                    out[id] = ref_val + slope * (nodes[id] - ref_node);
                return out;
            }
        };
    }
}
