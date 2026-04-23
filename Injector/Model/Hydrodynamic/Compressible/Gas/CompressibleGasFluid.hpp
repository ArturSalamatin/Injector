/**
 * @file CompressibleGasFluid.hpp
 * @brief Поле давления для сжимаемого газа в коллекторе.
 * @details Наследует @ref GPN::Hydrodynamic::SomeFluidField и реализует нестационарную
 *          фильтрацию газа с плотностью, зависящей от давления и температуры.
 *          Солвер пересоздаётся на каждом шаге по времени, поскольку
 *          коэффициенты уравнения зависят от текущего поля температуры.
 */
#pragma once

#include <numbers>
#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/FaceProperties.hpp>

#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleGasSolverFactory.hpp>

namespace GPN
{
    namespace GasHydrodynamic
    {
        /**
         * @brief Поле давления сжимаемого газа с зависящими от T и P свойствами.
         * @details На каждом вызове @ref set_pressure_field пересоздаёт
         *          солвер через @ref CompressibleGasSolverFactory с актуальными
         *          полями температуры и давления, после чего выполняет один шаг
         *          интегрирования и обновляет поле давления.
         * @tparam CollectorDataFactory_t Двухпараметровая шаблонная фабрика данных
         *         коллектора.
         * @tparam Grid2D_Rocks_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Fluid_t Тип газа (должен предоставлять density, K и т.д.).
         * @tparam Well_t Тип скважины.
         * @tparam History_t Тип истории режима работы скважины.
         */
        template <
            template <typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct CompressibleGasField
            : public Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t,
                  Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            /** @brief Тип исходной двумерной сетки (без разреза). */
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            /** @brief Псевдоним базового класса. */
            using Base = Hydrodynamic::SomeFluidField<
                CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            /** @brief Тип граничного условия по давлению на забое скважины. */
            using pressure_bc_type = typename Well_t::pressure_bc_type;

            /**
             * @brief Тип полностью неявного солвера давления для газа.
             * @details Использует @ref CompressibleGasSolverFactory::Capacity
             *          и @ref CompressibleGasSolverFactory::Laplace в качестве
             *          ёмкостного и диффузионного операторов.
             */
            using Solver_t =
                typename Well_t::template solver_type<
                    Grid2D_Rocks_t,
                    CompressibleGasSolverFactory::Capacity<Fluid_t>,
                    CompressibleGasSolverFactory::Laplace<Fluid_t>,
                    pressure_bc_type>;

            /**
             * @brief Конструктор поля давления газа.
             * @param start_time Начальный момент времени.
             * @param collector_data_factory Фабрика данных коллектора.
             * @param well Объект скважины.
             * @param history Разделяемый указатель на историю режима.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param overall_temperature Поле температуры по всей области.
             * @param overall_pressure Поле давления по всей области (изменяемое).
             */
            CompressibleGasField(
                const RealType start_time,
                const auto /*CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>*/ &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : Base{
                      start_time,
                      collector_data_factory,
                      well, history, grid2D_rocks,
                      overall_temperature, overall_pressure},
                  first_size{grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{grid2D_rocks->grid2D->second_coord().mesh_size()},
                  current_rock_pressure{grid2D_rocks->map(Base::P)}
            {
            }

            /**
             * @brief Возвращает проницаемость, умноженную на площадь граней
             *        контрольных объёмов, нормальных ко второй оси.
             * @return Константная ссылка на контейнер значений на гранях.
             */
            const auto &face_permeability_axes2() const
            {
                return Base::collector_data_factory.permeability_face_area_axes2();
            }

            /**
             * @brief Выполняет один шаг интегрирования уравнения давления газа.
             * @details Пересоздаёт солвер с актуальными полями T и P (нелинейность),
             *          выполняет один шаг, обновляет @ref P_prev и поле давления
             *          в области коллектора и на забое.
             * @tparam HistoryRecord_t Тип записи истории режима.
             * @tparam Functor2_t Тип функтора для давления на забое.
             * @param time_step Шаг по времени.
             * @param history_record Запись текущего интервала истории.
             * @param sandface_pressure Функтор, вычисляющий давление на забое
             *        по записи истории и давлению в коллекторе.
             */
            template <
                typename HistoryRecord_t,
                typename Functor2_t>
            void set_pressure_field(
                const RealType time_step,
                const HistoryRecord_t &history_record,
                const Functor2_t &&sandface_pressure)
            {
                solver = std::make_unique<CompressibleGasSolver<Solver_t>>(
                    CompressibleGasSolverFactory::create_solver_ptr(
                        Base::well, *this,
                        Base::collector_temperature,
                        get_rock_pressure(),
                        Base::current_time));

                solver->advance(time_step);
                // copy by value, rather then by reference
                Base::P_prev = Base::P;

                // set pressure in reservoir as a solution of respective problem
                Base::P.rightCols(second_size - Grid2D_Rocks_t::l_margin) =
                    get_solver()->get_state().cur_state;
                // get pressure at the sandface
                Base::P.leftCols(Grid2D_Rocks_t::l_margin).colwise() =
                    sandface_pressure(history_record, get_rock_pressure());

                Base::set_time(time_step, history_record);
            }

            /**
             * @brief Возвращает отображение текущего поля давления в области коллектора.
             * @return Константное отображение двумерного массива давлений коллектора.
             */
            const auto &get_rock_pressure() const
            {
                return current_rock_pressure;
            }

            /**
             * @brief Возвращает сырой указатель на внутренний солвер давления газа.
             * @return Указатель на @ref CompressibleGasSolver.
             */
            const auto get_solver() const
            {
                return solver.get();
            }

        private:
            /** @brief Владеющий указатель на солвер давления газа (пересоздаётся на каждом шаге). */
            std::unique_ptr<
                GasHydrodynamic::CompressibleGasSolver<Solver_t>>
                solver;
            /** @brief Число ячеек сетки по первой оси (вертикальной). */
            const ptrdiff_t first_size, second_size;

            /**
             * @brief Отображение поля давления @ref P базового класса
             *        на область коллектора (без скважинных узлов).
             */
            const cMapGridNodeValues2D current_rock_pressure;
        };
    } // Hydrodynamic
} // GPN
