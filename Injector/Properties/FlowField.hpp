/**
 * @file FlowField.hpp
 * @brief Поля скоростей (потоков) флюида на гранях контрольных объёмов двумерной сетки.
 * @details Содержит структуры для построения и хранения полей расхода флюида в резервуаре
 *          и скважине, в том числе расчёт тепловых потоков методом восходящего потока (upwind).
 */
#pragma once
#include <numeric>
#include <algorithm>
#include <cmath>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Каротажная кривая расхода флюида вдоль оси Z как функция радиальной координаты.
         * @details Наследует StepPropertyGrid и проверяет неотрицательность значений.
         *          Используется для задания вертикального расхода вдоль ствола скважины.
         */
        struct ZFlowRateLog
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из готовой каротажной кривой.
             * @param data Каротажная кривая расхода, значения которой должны быть неотрицательными.
             */
            ZFlowRateLog(
                const StepPropertyGrid &data)
                : StepPropertyGrid{data},
                  AssertNonNegative{data}
            {
            }
        };

        /**
         * @brief Фабрика для создания ZFlowRateLog из суммарного дебита скважины.
         * @details Создаёт профиль расхода, где весь дебит сосредоточен на входном (нижнем) узле сетки.
         */
        struct ZFlowRateLogFactory
        {
            /**
             * @brief Создаёт каротажную кривую вертикального расхода для заданного дебита скважины.
             * @tparam Grid_t Тип одномерной сетки.
             * @param well_rate Суммарный дебит скважины [м³/с].
             * @param grid1D Одномерная сетка вдоль оси Z.
             * @return Каротажная кривая вертикального расхода ZFlowRateLog.
             */
            template <typename Grid_t>
            static auto create(
                RealType well_rate,
                const Grid_t &grid1D)
            {
                assert(!std::isnan(well_rate) && !std::isinf(well_rate));
                const auto temp{make_rates(well_rate, grid1D)};
                return ZFlowRateLog{temp};
            }

        private:
            /**
             * @brief Строит StepPropertyGrid расхода: весь дебит в нулевом узле сетки.
             * @tparam Grid_t Тип одномерной сетки.
             * @param well_rate Суммарный дебит скважины [м³/с].
             * @param grid1D Одномерная сетка вдоль оси Z.
             * @return Ступенчатое поле расхода.
             */
            template <typename Grid_t>
            static StepPropertyGrid make_rates(
                RealType well_rate,
                const Grid_t &grid1D)
            {
                assert(!std::isnan(well_rate) && !std::isinf(well_rate));

                StepPropertyContainer verticle_rates_vals{
                    StepPropertyContainer::Zero(grid1D.mesh_size())};
                verticle_rates_vals(0ll) = well_rate;

                return {verticle_rates_vals,
                        grid1D};
            }
        };
    } // Logs

    namespace FaceProperties
    {
        /**
         * @brief Фабрика для создания матриц потоков флюида на гранях двумерной сетки.
         * @details Строит контейнеры FaceValuesContainer для вертикального (вдоль Axes1)
         *          и горизонтального (вдоль Axes2) направлений движения флюида.
         */
        struct FlowFieldFactory
        {
            /**
             * @brief Создаёт матрицу расхода вдоль первой оси (Z) из одномерного каротажа.
             * @details Значения каротажа транслируются по строкам матрицы (одинаковы для всех r).
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param log Каротажная кривая расхода вдоль первой оси.
             * @param grid2D Двумерная сетка.
             * @return Матрица расходов на гранях, нормальных к первой оси (размер dual_z × mesh_r).
             */
            template <typename Grid2D_t>
            static auto flow_in_dir1(
                const Logs::StepPropertyGrid &log,
                const Grid2D_t &grid2D)
            {
                assert(grid2D.second_coord().mesh_size() == log.size());
                FaceValuesContainer face_vals(grid2D.first_coord().dual_size(), log.size());
                face_vals.rowwise() = log.log_vals.transpose();
                return face_vals;
            }

            /**
             * @brief Создаёт матрицу расхода вдоль второй оси (R) из контейнера значений.
             * @details Значения контейнера транслируются по столбцам матрицы (одинаковы для всех z).
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param log Контейнер значений расхода по рядам (mesh_z).
             * @param grid2D Двумерная сетка.
             * @return Матрица расходов на гранях, нормальных к второй оси (размер mesh_z × dual_r).
             */
            template <typename Grid2D_t>
            static auto flow_in_dir2(
                const StepPropertyContainer &log,
                const Grid2D_t &grid2D)
            {
                assert(grid2D.first_coord().mesh_size() == log.size());
                FaceValuesContainer face_vals(log.size(), grid2D.second_coord().dual_size());
                face_vals.colwise() = log;
                return face_vals;
            }

            /**
             * @brief Создаёт матрицу расхода вдоль второй оси (R) из каротажной кривой.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param log Каротажная кривая расхода.
             * @param grid2D Двумерная сетка.
             * @return Матрица расходов на гранях, нормальных к второй оси.
             */
            template <typename Grid2D_t>
            static auto flow_in_dir2(
                const Logs::StepPropertyGrid &log,
                const Grid2D_t &grid2D)
            {
                return flow_in_dir2(log.log_vals, grid2D);
            }
        };

        /**
         * @brief Хранит поле расходов флюида в резервуаре на гранях контрольных объёмов двумерной сетки.
         * @details Содержит два компонента: потоки через грани с нормалью вдоль первой оси (Z)
         *          и потоки через грани с нормалью вдоль второй оси (R).
         */
        struct ReservoirFlowField
        {
            /** @brief Конструктор перемещения по умолчанию. */
            ReservoirFlowField(ReservoirFlowField &&) noexcept = default;
            /** @brief Оператор копирующего присваивания. */
            ReservoirFlowField &operator=(const ReservoirFlowField&) noexcept = default;

            /**
             * @brief Конструктор нулевого поля расходов на двумерной сетке.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param grid2D Двумерная сетка, задающая размеры контейнеров.
             */
            template <typename Grid2D_t>
            ReservoirFlowField(
                const Grid2D_t &grid2D)
                : axes1_as_face_normal{
                    FaceValuesContainer(
                        grid2D.first_coord().dual_size(),
                        grid2D.second_coord().mesh_size())},
                axes2_as_face_normal{
                    FaceValuesContainer(
                        grid2D.first_coord().mesh_size(),
                        grid2D.second_coord().dual_size())}
                {
                    axes1_as_face_normal.fill(0.0);
                    axes2_as_face_normal.fill(0.0);
                }

            /**
             * @brief Конструктор из готовых матриц расходов на гранях.
             * @param axes1_value Матрица расходов на гранях с нормалью вдоль первой оси.
             * @param axes2_value Матрица расходов на гранях с нормалью вдоль второй оси.
             */
            ReservoirFlowField(
                const FaceValuesContainer &axes1_value,
                const FaceValuesContainer &axes2_value)
                : axes1_as_face_normal{axes1_value},
                  axes2_as_face_normal{axes2_value}
            {
            }

            /**
             * @brief Конструктор из каротажных кривых расходов вдоль каждой оси.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param axes1_value Каротажная кривая расходов вдоль первой оси.
             * @param axes2_value Каротажная кривая расходов вдоль второй оси.
             * @param grid2D Двумерная сетка.
             */
            template <typename Grid2D_t>
            ReservoirFlowField(
                const Logs::StepPropertyGrid &axes1_value,
                const Logs::StepPropertyGrid &axes2_value,
                const Grid2D_t &grid2D)
                : ReservoirFlowField{
                      FlowFieldFactory::flow_in_dir1(axes1_value, grid2D),
                      FlowFieldFactory::flow_in_dir2(axes2_value, grid2D)}
            {
            }

            /** @brief Матрица расходов на гранях контрольных объёмов с нормалью вдоль первой оси (Z). */
            FaceValuesContainer axes1_as_face_normal;
            /** @brief Матрица расходов на гранях контрольных объёмов с нормалью вдоль второй оси (R). */
            FaceValuesContainer axes2_as_face_normal;
        };

        /**
         * @brief Умножает компоненты поля расходов на постоянную объёмную теплоёмкость флюида.
         * @param flow Поле расходов флюида (изменяется in-place).
         * @param fluid_vol_heatcapacity Объёмная теплоёмкость флюида [Дж/(м³·К)].
         */
        void multiply(ReservoirFlowField &flow, RealType fluid_vol_heatcapacity)
        {
            flow.axes1_as_face_normal *= fluid_vol_heatcapacity;
            flow.axes2_as_face_normal *= fluid_vol_heatcapacity;
        }

        /**
         * @brief Умножает компоненты поля расходов на значения теплоёмкости из функтора.
         * @param flow Поле расходов флюида (изменяется in-place).
         * @param heat_capacity_calculator Функтор, предоставляющий множители теплоёмкости
         *        для вертикального и горизонтального потоков.
         */
        void multiply(ReservoirFlowField &flow, auto &&heat_capacity_calculator)
        {
            flow.axes1_as_face_normal *= heat_capacity_calculator.factor_at_vert_flux();
            flow.axes2_as_face_normal *= heat_capacity_calculator.factor_at_hor_flux();
        }

        /**
         * @brief Фабрика для построения полей расходов из данных скважины и резервуара.
         * @details Обеспечивает создание ReservoirFlowField для различных сценариев:
         *          из профиля скважины, из каротажных кривых, нулевой поток, горизонтальный поток.
         */
        struct FlowFactory
        {
            /**
             * @brief Создаёт поле расходов из профиля скважины (WFP, RFP, цементные потоки).
             * @details Формирует полное поле расходов с учётом граничных условий на оси симметрии,
             *          вблизи трубы и цементного кольца. Вертикальный профиль в трубе вычисляется
             *          как кумулятивная сумма радиальных потоков.
             * @tparam Record_t Тип записи истории эксплуатации скважины.
             * @tparam Well_t Тип модели скважины.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param history_record Запись истории с суммарным дебитом и прочими параметрами.
             * @param well Объект модели скважины, предоставляющий профили WFP, RFP и цементных потоков.
             * @param grid2D Двумерная сетка.
             * @return Поле расходов ReservoirFlowField, согласованное с профилем скважины.
             */
            template <typename Record_t, typename Well_t, typename Grid2D_t>
            static auto create_from_well(
                const Record_t &history_record,
                const Well_t &well,
                const Grid2D_t &grid2D)
            {
                // flow at the tube radius
                const auto wfp_vals{well.get_WFP(history_record)};
                const auto rfp_vals{well.get_RFP(history_record)};
                const auto cement_verticle_flow_vals{well.get_verticle_cement_flow(history_record)};
#pragma region AXES2-AS-FACENORMAL
                // assume reservoir flow profile by default in the entire domain
                auto axes2_as_face_normal{FlowFieldFactory::flow_in_dir2(rfp_vals, grid2D)};
                // fix horizontal flow to take boundary conditions, the well and its competion into account
                axes2_as_face_normal.col(0ll) = 0.0;      // boundary condition, zero flux at the axis of symmetry
                axes2_as_face_normal.col(1ll) = wfp_vals; // flow at the tube inner radius
                axes2_as_face_normal.col(2ll) = wfp_vals; // flow at the cement inner radius
#pragma endregion
#pragma region AXES1-AS-FACENORMAL
                // assume by default zero verticle flux in the entire domain
                FaceValuesContainer axes1_as_face_normal{
                    FaceValuesContainer::Zero(
                        grid2D.first_coord().dual_size(),
                        grid2D.second_coord().mesh_size())};

                { // set the flow in tube
                    // cumsum of rfp flow rates
                    LogValuesContainer cum_sum{LogValuesContainer::Zero(grid2D.first_coord().dual_size())};
                    std::partial_sum(wfp_vals.cbegin(), wfp_vals.cend(), cum_sum.begin() + 1ll, std::plus<RealType>());
                    // residual flowrate along the well
                    const LogValuesContainer z_flow{history_record.rate - cum_sum};

                    axes1_as_face_normal.col(0ll) = z_flow;
                }
                {
                    // the verticle flow in tube-wall::annulus::column-wall
                    // is zero, as assumed by default for every node
                }
                { // set the verticle flow in cement
                    axes1_as_face_normal.col(2ll) = cement_verticle_flow_vals;
                }
#pragma endregion
                return ReservoirFlowField{
                    axes1_as_face_normal,
                    axes2_as_face_normal};
            }

            /**
             * @brief Создаёт поле расходов из каротажной кривой горизонтального потока и записи истории.
             * @tparam Record_t Тип записи истории эксплуатации скважины.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param axes1_value Каротажная кривая горизонтального (радиального) потока.
             * @param history_record Запись истории, задающая суммарный дебит скважины.
             * @param grid2D Двумерная сетка.
             * @return Поле расходов ReservoirFlowField.
             */
            template <typename Record_t, typename Grid2D_t>
            static auto create(
                const Logs::StepPropertyGrid &axes1_value,
                const Record_t &history_record,
                const Grid2D_t &grid2D)
            {
                assert(std::isnormal(history_record.rate));
                return ReservoirFlowField{
                    Logs::ZFlowRateLogFactory::create(history_record.rate, grid2D.second_coord()),
                    axes1_value,
                    grid2D};
            }

            /**
             * @brief Создаёт нулевое поле расходов (статическое состояние) на двумерной сетке.
             * @tparam IsPermeable_t Тип индикатора проницаемости.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param is_permeable Индикатор проницаемости слоёв.
             * @param grid2D Двумерная сетка.
             * @return Нулевое поле расходов ReservoirFlowField.
             */
            template <typename IsPermeable_t, typename Grid2D_t>
            static auto zero_flow(
                const IsPermeable_t &is_permeable,
                const Grid2D_t &grid2D)
            {
                return horizontal_flow(0.0, is_permeable, grid2D);
            }

            /**
             * @brief Создаёт поле горизонтального расхода с заданным дебитом на проницаемых слоях.
             * @tparam IsPermeable_t Тип индикатора проницаемости.
             * @tparam Grid2D_t Тип двумерной сетки.
             * @param rate Суммарный дебит по горизонтальному направлению [м³/с].
             * @param is_permeable Индикатор проницаемости; нулевой дебит на непроницаемых слоях.
             * @param grid2D Двумерная сетка.
             * @return Поле расходов ReservoirFlowField с горизонтальной компонентой.
             */
            template <typename IsPermeable_t, typename Grid2D_t>
            static auto horizontal_flow(
                RealType rate,
                const IsPermeable_t &is_permeable,
                const Grid2D_t &grid2D)
            {
                const Logs::StepProperty rfp{(is_permeable.log_vals * StepPropertyContainer::Constant(grid2D.first_coord().mesh_size(), rate)).eval()};
                return ReservoirFlowField{
                    Logs::ZFlowRateLogFactory::create(0.0, grid2D.second_coord()),
                    Logs::RFP_weights{Logs::StepPropertyGrid{rfp, is_permeable.grid},
                              is_permeable},
                    grid2D};
            }
        };

        /**
         * @brief Тепловой поток флюида на гранях контрольных объёмов с разбиением на положительную и отрицательную части.
         * @details Наследует ReservoirFlowField и дополнительно хранит upwind-компоненты потока
         *          (положительную и отрицательную) для каждой оси. Используется при решении
         *          уравнения теплопереноса конвективным слагаемым.
         */
        struct HeatFlowField
            : public ReservoirFlowField
        {
            /** @brief Оператор копирующего присваивания. */
            HeatFlowField &operator=(const HeatFlowField&) noexcept = default;

            /**
             * @brief Конструктор из поля расходов и постоянной объёмной теплоёмкости.
             * @details Умножает компоненты потока на теплоёмкость и разбивает их на
             *          положительную и отрицательную части по схеме upwind.
             * @param flow_field Поле расходов флюида (перемещается в базовый класс).
             * @param volumetric_heat_capacity Объёмная теплоёмкость флюида [Дж/(м³·К)].
             */
            HeatFlowField(
                ReservoirFlowField &&flow_field,
                const RealType volumetric_heat_capacity)
                : ReservoirFlowField{std::move(flow_field)}
            {
                multiply(*this, volumetric_heat_capacity);

                axes2_as_face_normal_pos = (axes2_as_face_normal + axes2_as_face_normal.abs()) / 2.0;
                axes2_as_face_normal_neg = (axes2_as_face_normal - axes2_as_face_normal.abs()) / 2.0;

                axes1_as_face_normal_pos = (axes1_as_face_normal + axes1_as_face_normal.abs()) / 2.0;
                axes1_as_face_normal_neg = (axes1_as_face_normal - axes1_as_face_normal.abs()) / 2.0;
                {
                    assert(axes2_as_face_normal_pos.cols() == axes2_as_face_normal.cols());
                    assert(axes2_as_face_normal_neg.cols() == axes2_as_face_normal.cols());
                    assert(axes1_as_face_normal_pos.cols() == axes1_as_face_normal.cols());
                    assert(axes1_as_face_normal_neg.cols() == axes1_as_face_normal.cols());
                }
            }

            /**
             * @brief Конструктор из поля расходов и функтора теплоёмкости.
             * @details Умножает компоненты потока через функтор и разбивает их на
             *          положительную и отрицательную части по схеме upwind.
             * @param flow_field Поле расходов флюида (перемещается в базовый класс).
             * @param heat_capacity_functor Функтор с методами factor_at_vert_flux() и factor_at_hor_flux().
             */
            HeatFlowField(
                ReservoirFlowField &&flow_field,
                const auto&& heat_capacity_functor)
                : ReservoirFlowField{std::move(flow_field)}
            {
                multiply(*this, std::move(heat_capacity_functor));

                axes2_as_face_normal_pos = (axes2_as_face_normal + axes2_as_face_normal.abs()) / 2.0;
                axes2_as_face_normal_neg = (axes2_as_face_normal - axes2_as_face_normal.abs()) / 2.0;

                axes1_as_face_normal_pos = (axes1_as_face_normal + axes1_as_face_normal.abs()) / 2.0;
                axes1_as_face_normal_neg = (axes1_as_face_normal - axes1_as_face_normal.abs()) / 2.0;
                {
                    assert(axes2_as_face_normal_pos.cols() == axes2_as_face_normal.cols());
                    assert(axes2_as_face_normal_neg.cols() == axes2_as_face_normal.cols());
                    assert(axes1_as_face_normal_pos.cols() == axes1_as_face_normal.cols());
                    assert(axes1_as_face_normal_neg.cols() == axes1_as_face_normal.cols());
                }
            }

            /** @brief Положительная часть теплового потока через грани с нормалью вдоль первой оси (Z). */
            FaceValuesContainer axes1_as_face_normal_pos;
            /** @brief Отрицательная часть теплового потока через грани с нормалью вдоль первой оси (Z). */
            FaceValuesContainer axes1_as_face_normal_neg;
            /** @brief Положительная часть теплового потока через грани с нормалью вдоль второй оси (R). */
            FaceValuesContainer axes2_as_face_normal_pos;
            /** @brief Отрицательная часть теплового потока через грани с нормалью вдоль второй оси (R). */
            FaceValuesContainer axes2_as_face_normal_neg;
        };

    } // Properties
} // GPN
