/**
 * @file HeatBoundaryConditions.hpp
 * @brief Граничные условия уравнения теплопереноса в пласте и скважине.
 * @details Определяет структуру HeatBC, которая динамически выбирает тип граничных условий
 *          на внешней границе (восточная граница) в зависимости от направления потока:
 *          условие второго рода при закачке или геотермический профиль (первый род) при добыче.
 */
#pragma once

#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/History/History.hpp>

namespace GPN
{
    namespace Heat
    {
        /**
         * @brief Граничные условия уравнения теплопереноса.
         * @details Наследует GeneralBC и динамически устанавливает тип граничного условия
         *          на восточной границе области (внешний контур пласта) по знаку градиента
         *          давления: при закачке — условие второго рода (задан поток * T_вход),
         *          при оттоке — условие первого рода (геотерма).
         * @tparam Fieldfactory_t Тип фабрики полей скорости/давления:
         *         FaceProperties::CompressibleRatesFactory или FaceProperties::IncompressibleRatesFactory.
         */
        template <typename Fieldfactory_t>
        struct HeatBC : public BoundaryConditions::GeneralBC
        {
            /**
             * @brief Конструктор граничных условий теплопереноса.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param grid Двумерная сетка расчётной области.
             * @param functor Функтор граничных условий (задаёт значения на границе).
             * @param field_factory Фабрика полей давления и скоростей флюида.
             */
            template <typename Grid2D_t>
            HeatBC(const cptr<Grid2D_t> &grid,
                   cptr<const BCFunctorBase> functor,
                   const cptr<Fieldfactory_t> field_factory)
                : BoundaryConditions::GeneralBC{grid, functor, BoundaryCondition::BCType::second},
                  field_factory{field_factory},
                  history{field_factory->history}
            {
            }

            /**
             * @brief Устанавливает типы граничных условий на момент времени @p t.
             * @details Для каждого ряда ячеек на восточной границе анализирует градиент давления:
             *          если давление во внутренней ячейке выше, чем во внешней (закачка),
             *          то ставится условие второго рода; иначе — условие первого рода (геотерма).
             * @param t Момент времени, для которого определяются граничные условия.
             */
            void set_bc_type(const RealType t)
            {
                this->t = t;
                // external contour
                const auto ext_collector_pressure{field_factory->get_pressure_field().rightCols(2ll)};
                for (auto row{0ll}; row < field_factory->grid2D->first_coord().mesh_size(); ++row)
                {
                    const RealType p_inner{ext_collector_pressure(row, 0)};
                    const RealType p_outer{ext_collector_pressure(row, 1)};
                    const RealType tol{1e-6 * std::max(std::abs(p_inner), std::abs(p_outer))};
                    if (p_inner > p_outer + tol)
                        // pressure drops toward external boundary: flow INTO the well (injection)
                        east_bc_type[row] = BoundaryCondition::BCType::second;
                    else
                        // pressure drops toward the well or nearly uniform: geothermal BC
                        east_bc_type[row] = BoundaryCondition::BCType::first;
                }
            }

            /**
             * @brief Устанавливает типы граничных условий для шага интегрирования.
             * @details Делегирует вызов в set_bc_type(cur_time + step).
             * @param cur_time Текущий момент времени.
             * @param step Размер временного шага.
             */
            void set_bc_type(const RealType cur_time, const RealType step)
            {
                set_bc_type(cur_time + step);
            }

        protected:
            /** @brief Фабрика полей давления и скоростей флюида в пласте. */
            const cptr<Fieldfactory_t> field_factory;
            /** @brief История временных шагов моделирования. */
            const cptr<History> history;
        };
    } // Heat
} // GPN