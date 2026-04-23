/**
 * @file CompressibleFluid.hpp
 * @brief Поле давления для сжимаемого флюида в коллекторе.
 * @details Наследует @ref GPN::Hydrodynamic::SomeFluidField и добавляет полностью неявный
 *          солвер давления для сжимаемой среды. На каждом шаге решает
 *          дискретизированное уравнение фильтрации и обновляет поле давления
 *          в области коллектора и на забое скважины.
 */
#pragma once

#include <numbers>
#include <memory>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>

#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/CompressibleFluidSolver.hpp>
#include <Injector/Model/ReservoirProduction/CompressibleFluidSolverFactory.hpp>

#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/FullImplicit/Solver.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        /**
         * @brief Поле давления сжимаемого флюида (жидкость с упругостью среды).
         * @details Хранит объект полностью неявного солвера давления
         *          (@ref CompressibleFluidSolver), который создаётся через
         *          @ref CompressibleFluidSolverFactory и обновляется при каждом
         *          вызове @ref set_pressure_field, чтобы учесть изменение поля температуры. 
         *          Поддерживает граничные условия
         *          I рода (заданное давление) и II рода (заданный расход)
         *          на забое скважины в зависимости от типа @p Well_t.
         * @tparam CollectorDataFactory_t Двухпараметровая шаблонная фабрика данных
         *         коллектора (флюид, сетка).
         * @tparam Grid2D_Rocks_t Тип двумерной сетки с параметрами горных пород.
         * @tparam Fluid_t Тип сжимаемого флюида.
         * @tparam Well_t Тип скважины (определяет тип граничного условия).
         * @tparam History_t Тип истории режима работы скважины.
         */
        template <
            template <typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct CompressibleFluidField
            : public Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t,
                  Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            /** @brief Тип исходной двумерной сетки (без разреза). */
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            /** @brief Псевдоним базового класса. */
            using Base = Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            using Base::grid2D;
            using Base::P;
            using Base::P_prev;
            using Base::well;
            /** @brief Тип гидродинамического граничного условия скважины. */
            using hydro_bc_type = typename Well_t::hydro_bc_type;

            /**
             * @brief Тип полностью неявного солвера давления.
             * @details Выбирается в зависимости от типа скважины через
             *          `solver_type` — метатип внутри @p Well_t.
             */
            using Solver_t =
                typename Well_t:: template solver_type<
                    Grid2D_Rocks_t,
                    Properties::MediumCompressibility<Grid2D_Rocks_t>,
                    EqSolver::EmptyConvectionField,
                    hydro_bc_type>;

            /**
             * @brief Конструктор поля давления сжимаемого флюида.
             * @param start_time Начальный момент времени.
             * @param collector_data_factory Фабрика данных коллектора.
             * @param well Объект скважины.
             * @param history Разделяемый указатель на историю режима.
             * @param grid2D_rocks Разделяемый указатель на сетку с породами.
             * @param overall_temperature Поле температуры по всей области.
             * @param overall_pressure Поле давления по всей области (изменяемое).
             */
            CompressibleFluidField(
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
                  face_mobility{collector_data_factory.laplace_factor()
                //    LiquidFaceProperties::Rocks::RocksFaceProps{collector_data_factory, grid2D_rocks}.mobility
                },
                  first_size{grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{grid2D_rocks->grid2D->second_coord().mesh_size()}
            {
                solver = std::make_unique<CompressibleFluidSolver<Solver_t>>(
                        CompressibleFluidSolverFactory::create_solver_ptr(well, *this)
                );
            }

            /**
             * @brief Выполняет один шаг интегрирования: решает уравнение давления
             *        и обновляет поля давления в коллекторе и на забое.
             * @details После решения обновляет @ref P_prev (копирует текущее P),
             *          записывает решение солвера в правые столбцы @ref P (коллектор),
             *          а функтор @p sandface_pressure — в левые столбцы (забой).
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
                Functor2_t &&sandface_pressure)
            {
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
             * @brief Возвращает текущее поле давления в области коллектора
             *        (без скважинных узлов).
             * @return Константная ссылка на двумерный массив давлений коллектора.
             */
            const auto &get_rock_pressure() const
            {
                return get_solver()->get_state().cur_state;
            }

            /**
             * @brief Возвращает сырой указатель на внутренний солвер давления.
             * @return Указатель на @ref CompressibleFluidSolver.
             */
            const auto get_solver() const
            {
                return solver.get();
            }

            /**
             * @brief Подвижность флюида на гранях контрольных объёмов
             *        (коэффициент Лапласа: k/μ, умноженный на геометрические факторы).
             */
            const FaceProperties::Mobility<Grid2D_Rocks_t> face_mobility;

        private:
            /** @brief Владеющий указатель на солвер давления для сжимаемого флюида. */
            std::unique_ptr<CompressibleFluidSolver<Solver_t>> solver;
            /** @brief Число ячеек сетки по первой оси (вертикальной). */
            const ptrdiff_t first_size, second_size;
        };
    } // Hydrodynamic
} // GPN