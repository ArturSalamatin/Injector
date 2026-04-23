/**
 * @file ZeroRatesFactory.hpp
 * @brief Фабрика нулевых потоков для граничных условий без закачки.
 *
 * Используется в случаях, когда нагнетание отсутствует: создаёт нулевое поле
 * тепловых потоков и инициализирует поле давления из внешних граничных условий.
 */

#pragma once
#include <memory>
#include <limits>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace FaceProperties
    {
        /**
         * @brief Фабрика нулевых потоков для двумерной сетки.
         *
         * @details Реализует интерфейс фабрики потоков для случая нулевой закачки:
         * - тепловые потоки через все грани равны нулю;
         * - давление задаётся из внешнего каротажного профиля (ExternalPressure).
         *
         * Используется как заглушка в режимах, когда скважина не работает,
         * или как базовый случай при инициализации расчёта.
         *
         * @tparam Grid2D_t Тип двумерной расчётной сетки.
         */
        template <typename Grid2D_t>
        struct ZeroRatesFactory
        {
            /**
             * @brief Конструктор фабрики нулевых потоков.
             *
             * @details Создаёт нулевое поле тепловых потоков через все грани
             * и инициализирует поле давления из каротажного профиля ext_pressure.
             *
             * @param grid2D       Двумерная расчётная сетка.
             * @param is_permeable Каротажный профиль проницаемости слоёв.
             * @param ext_pressure Каротажный профиль внешнего (пластового) давления.
             */
            ZeroRatesFactory(
                const cptr<Grid2D_t> grid2D,
                const Logs::IsPermeable &is_permeable,
                const Logs::ExternalPressure &ext_pressure)
                : heat_flow_field{
                      std::make_shared<FaceProperties::HeatFlowField>(
                          FaceProperties::FlowFactory::zero_flow(
                              is_permeable, *grid2D),
                          1.0)},
                  P_ext{Properties::FieldFactory::create(ext_pressure, grid2D)},
                  grid2D{grid2D}
            {
            }

            /**
             * @brief Обновление поля потоков (заглушка).
             *
             * @details Метод не выполняет никаких действий, так как потоки
             * всегда равны нулю независимо от времени и расхода.
             *
             * @param tau  Время (игнорируется).
             * @param rate Расход (игнорируется).
             */
            void set_flow_field(double, RealType)
            {
            }

            /**
             * @brief Возвращает нулевое поле вклада эффекта Джоуля–Томсона.
             *
             * @details При нулевом расходе конвективный перенос и эффект Джоуля–Томсона отсутствуют.
             *
             * @return Двумерный массив нулей размером (nz × nr).
             */
            const auto get_spatial_JT_contribution() const
            {
                return GridNodeValues2D::Zero(
                    grid2D->first_coord().mesh_size(),
                    grid2D->second_coord().mesh_size());
            }

            /**
             * @brief Возвращает тепловые потоки через грани, нормальные к первой оси (полные).
             * @return Ссылка на массив тепловых потоков через грани по первой оси.
             */
            const auto &get_heat_flow_in_axes1() const
            {
                return heat_flow_field->axes1_as_face_normal;
            }

            /**
             * @brief Возвращает тепловые потоки через грани, нормальные к второй оси (полные).
             * @return Ссылка на массив тепловых потоков через грани по второй оси.
             */
            const auto &get_heat_flow_in_axes2() const
            {
                return heat_flow_field->axes2_as_face_normal;
            }

            /**
             * @brief Возвращает положительную часть тепловых потоков через грани по первой оси.
             * @return Ссылка на массив положительных тепловых потоков по первой оси.
             */
            const auto &get_heat_flow_in_axes1_pos() const
            {
                return heat_flow_field->axes1_as_face_normal_pos;
            }

            /**
             * @brief Возвращает положительную часть тепловых потоков через грани по второй оси.
             * @return Ссылка на массив положительных тепловых потоков по второй оси.
             */
            const auto &get_heat_flow_in_axes2_pos() const
            {
                return heat_flow_field->axes2_as_face_normal_pos;
            }

            /**
             * @brief Возвращает отрицательную часть тепловых потоков через грани по первой оси.
             * @return Ссылка на массив отрицательных тепловых потоков по первой оси.
             */
            const auto &get_heat_flow_in_axes1_neg() const
            {
                return heat_flow_field->axes1_as_face_normal_neg;
            }

            /**
             * @brief Возвращает отрицательную часть тепловых потоков через грани по второй оси.
             * @return Ссылка на массив отрицательных тепловых потоков по второй оси.
             */
            const auto &get_heat_flow_in_axes2_neg() const
            {
                return heat_flow_field->axes2_as_face_normal_neg;
            }

            /**
             * @brief Возвращает поле пластового давления.
             * @return Поле давления, инициализированное из каротажного профиля ExternalPressure.
             */
            const auto get_pressure_field() const
            {
                return P_ext;
            }

        public:
            const cptr<Grid2D_t> grid2D; ///< Двумерная расчётная сетка.

        protected:
            const cptr<FaceProperties::HeatFlowField> heat_flow_field; ///< Нулевое поле тепловых потоков.
            const Properties::Pressure<Grid2D_t> P_ext;                ///< Поле пластового давления.
        };
    } // FaceProperties
} // GPN
