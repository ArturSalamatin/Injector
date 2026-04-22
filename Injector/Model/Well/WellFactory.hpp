/** @file WellFactory.hpp
 * @brief Фабрика объекта WellHoles по данным завершения скважины (Completion).
 * @details Создаёт геометрический дескриптор скважины на основе профиля обсадки.
 */
#pragma once

#include <Injector/Model/Completion.hpp>
#include <Injector/Model/Well/WellHoles.hpp>

namespace GPN
{
    /** @brief Фабрика для создания объекта WellHoles по данным Completion.
     * @details Извлекает радиусы потока, колонны и призабойной поверхности из объекта обсадки.
     */
    struct WellHolesFactory
    {
        /** @brief Создать объект WellHoles из данных обсадки скважины.
         * @param completion профиль обсадки скважины с переменными кольцами
         * @return объект WellHoles с заданными радиусами
         */
        static WellHoles create(const Completion::Casing<Completion::VarRing>& completion)
        {
            return WellHoles{
                TubeInnerRadius{completion.flow_radius(0ll)},
                ColumnOuterRadius{completion.column_outer_radius(0ll)},
                SandfaceRadius{completion.sandface_radius(0ll)}};
        }
    };

} // GPN