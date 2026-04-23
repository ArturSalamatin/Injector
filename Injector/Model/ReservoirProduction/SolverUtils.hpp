/**
 * @file SolverUtils.hpp
 * @brief Утилиты для построения вспомогательных членов солверов.
 * @details Содержит структуру @ref GPN::Utils::Utils с вспомогательными статическими
 *          методами, используемыми при инициализации солверов давления.
 */
#pragma once

#include <Injector/Properties/PhysicalField.hpp>

namespace GPN
{
    namespace Utils
    {
        /**
         * @brief Вспомогательные утилиты для построения компонентов солверов.
         */
        struct Utils
        {
            /**
             * @brief Создаёт поле скорректированного ёмкостного члена для
             *        непроницаемых слоёв.
             * @details Формирует двумерное поле из лог-индикатора проницаемых
             *          слоёв, отображённое на двумерную сетку с породами.
             *          Используется для придания единичного ёмкостного
             *          члена узлам в непроницаемых слоях, чтобы СЛАУ оставалась
             *          невырожденной.
             * @tparam IsPermeable_t Тип лог-индикатора проницаемых слоёв.
             * @param is_permeable Лог-индикатор проницаемых слоёв
             *        (0 — непроницаемый слой, 1 — проницаемый).
             * @param grid2D_rocks Разделяемый указатель на сетку с параметрами
             *        горных пород.
             * @return Поле @ref Properties::Field, содержащее значения индикатора
             *         непроницаемых узлов @f$ (1 - \text{is\_permeable}) @f$.
             */
            template <typename IsPermeable_t>
            const static auto make_corrected_capacity_term(
                const IsPermeable_t &is_permeable,
                const auto grid2D_rocks)
            {
                return Properties::FieldFactory::create(
                    StepPropertyContainer{is_permeable.log_vals},
                    grid2D_rocks);
            }
        };

    } // Utils
} // GPN
