/**
 * @file CompressibleRatesFactory.hpp
 * @brief Фабрика расходов для сжимаемого (жидкого) флюида.
 * @details Наследует @ref GPN::FaceProperties::SomeRatesFactory и реализует вычисление объёмных
 *          расходов на гранях контрольных объёмов через закон Дарси
 *          для сжимаемого флюида с заданной подвижностью.
 */
#pragma once

#include <cassert>
#include <vector>

#include <Injector/Grids/Defines.h>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/FaceProperties.hpp>
#include <Injector/Properties/JT_FieldFactory.hpp>

#include <Injector/Model/Hydrodynamic/SomeRatesFactory.hpp>

namespace GPN
{
    namespace FaceProperties
    {
        /**
         * @brief Фабрика расходов для сжимаемого флюида (жидкость с упругостью среды).
         * @details Вычисляет расходы на гранях контрольных объёмов по закону Дарси:
         *          @f$ q_{ij} = M_{ij} (P_i - P_j) @f$,
         *          где @f$ M_{ij} @f$ — коэффициент подвижности на грани, умноженный
         *          на площадь и геометрический фактор @f$ 2\pi h @f$.
         * @tparam Grid2D_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         * @tparam Fluid_t Тип флюида.
         * @tparam Hydrodynamics_t Тип объекта поля давления.
         */
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct CompressibleRatesFactory
            : public SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
        {
            /** @brief Псевдоним базового класса. */
            using Base = SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
            using Base::first_size;
            using Base::fluid;
            using Base::get_history_record;
            using Base::get_pressure_field;
            using Base::history;
            using Base::second_size;
            using Base::solution;

            /**
             * @brief Конструктор фабрики расходов сжимаемого флюида.
             * @details Вычисляет @ref mobility_factor как произведение подвижности
             *          на гранях ко второй оси на геометрический фактор @f$ 2\pi h @f$.
             *          Выполняет проверки размерностей и корректности значений.
             * @param pressure_field Разделяемый указатель на поле давления.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param well Изменяемый указатель на объект скважины.
             * @param history Изменяемый указатель на историю режима.
             * @param fluid Константная ссылка на объект флюида.
             */
            CompressibleRatesFactory(
                cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const ptr<Well_t> well,
                const ptr<History_t> history,
                const Fluid_t &fluid,
                const GridNodeValues2D &overall_temperature)
                : Base{pressure_field, grid2D_rocks, well, history, fluid},
                  //  face_mobility{pressure_field->face_mobility},
                  mobility_factor{
                      set_mobility_factor(
                          pressure_field->face_mobility.face_vals_axes2,
                          grid2D_rocks->first_coord().control_volumes)},
                  overall_temperature{overall_temperature}
            {
                const auto &face_mobility{pressure_field->face_mobility};
                assert(face_mobility.face_vals_axes1.rows() == first_size - 1ll);
                assert(face_mobility.face_vals_axes1.cols() == second_size - Grid2D_t::l_margin);
                assert(face_mobility.face_vals_axes2.rows() == first_size);
                assert(face_mobility.face_vals_axes2.cols() == second_size - Grid2D_t::l_margin - 1ll);

                for (auto col{Grid2D_t::l_margin + 1ll}, count{0ll}; col < second_size; ++col, ++count)
                {
                    for (auto row{0ll}; row < mobility_factor.rows(); ++row)
                        assert(!std::isnan(mobility_factor(row, count)) && !std::isinf(mobility_factor(row, count)));
                }
            }

            /**
             * @brief Обновляет поле потоков на следующем шаге по времени.
             * @details Расход на грани контрольного объёма между соседними
             *          ячейками вычисляется как:
             *          @f$ q = M \cdot (P_{i-1} - P_i) @f$,
             *          где @f$ M @f$ — @ref mobility_factor.
             *          Теплоёмкость флюида считается постоянной (объёмная теплоёмкость).
             * @param t Текущий момент времени.
             * @param t_step Шаг до следующего момента.
             */
            void set_flow_field(
                double t, RealType t_step)
            {
                const auto &fluid_{fluid};
                const auto &mob_factor{mobility_factor};

                Base::set_flow_field(
                    t, t_step,
                    // rates setter in collector
                    [&mob_factor](const ptrdiff_t count, const ptrdiff_t col, const auto &P)
                    {
                        return (mob_factor.col(count) * (P.col(col - 1ll) - P.col(col))).eval();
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

        protected:
            /**
             * @brief Коэффициент подвижности на гранях контрольных объёмов,
             *        нормальных ко второй оси, умноженный на @f$ 2\pi h @f$.
             * @details Размер: (first_size) × (second_size - l_margin - 1).
             */
            const FaceValuesContainer mobility_factor;
            const GridNodeValues2D &overall_temperature;

        private:
            /**
             * @brief Вычисляет @ref mobility_factor из подвижности на гранях и
             *        размеров контрольных объёмов по первой оси.
             * @param mobility Подвижность на гранях, нормальных ко второй оси.
             * @param h Размеры контрольных объёмов по первой оси.
             * @return Произведение mobility * (h * 2π).
             */
            static auto set_mobility_factor(const auto &mobility, const auto &h)
            {
                const auto pi{std::numbers::pi_v<RealType>};
                return FaceValuesContainer{mobility.colwise() * (h * 2.0 * pi)};
            }
        };

    } // FaceProperties
} // GPN
