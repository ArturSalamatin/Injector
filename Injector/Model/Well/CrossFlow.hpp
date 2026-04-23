/** @file CrossFlow.hpp
 * @brief Модели поперечных перетоков (cross-flow) сквозь цементный кольцевой зазор скважины.
 * @details Содержит дескрипторы одиночного поперечного перетока и обработчик множества перетоков,
 * а также вспомогательную функцию сборки профиля WFP из RFP с учётом сквозных перетоков.
 */
#pragma once

#include <vector>
#include <algorithm>
#include <iterator>
#include <optional>
#include <limits>

#include <Injector/Grids/Defines.h>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>

namespace GPN
{
    namespace CrossFlow
    {
        /** @brief Дескриптор одиночного поперечного перетока.
         * @details Описывает вертикальный поток флюида в цементном кольцевом зазоре,
         * возникающий из-за одного отверстия в колонне, направленного к проницаемому пласту.
         * Реализует квазистационарный баланс масс: div(rho*v) = 0.
         */
        struct SingleCrossFlow
        {
            /** @brief Конструктор дескриптора вертикального потока в цементе от одного отверстия в колонне.
             * @param some_log произвольный лог для получения указателя на сетку и размера log_vals
             * @param from_id индекс контрольного объёма с отверстием в колонне
             * @param to_id индекс контрольного объёма с отверстием в зоне призабойной поверхности
             * @param flux_amount элемент профиля RFP (поток на призабойной поверхности)
             */
            SingleCrossFlow(
                const Logs::StepPropertyGrid &some_log,
                const std::ptrdiff_t from_id,
                const std::ptrdiff_t to_id,
                const RealType flux_amount = 0.0) // RFP value
                : verticle_flux{
                      StepPropertyContainer::Zero(
                          some_log.grid.dual_nodes.rows())},
                  from_id{from_id}, to_id{to_id}, dir{get_dir(from_id, to_id)}
            {
                assert((from_id >= 0ll) && (from_id < some_log.log_vals.rows()));
                assert((to_id >= 0ll) && (to_id < some_log.log_vals.rows()));

                set_flux(flux_amount);
            }

            /** @brief Индекс начального контрольного объёма (с отверстием в колонне). */
            const std::ptrdiff_t from_id;
            /** @brief Индекс конечного контрольного объёма (у проницаемого пласта). */
            const std::ptrdiff_t to_id;
            /** @brief Направление потока: +1.0 — вниз, -1.0 — вверх. */
            const RealType dir;
            /** @brief Вертикальный массовый поток в цементном зазоре (значения на сопряжённых узлах сетки). */
            const StepPropertyContainer verticle_flux;

            /** @brief Установить поток из профиля RFP.
             * @param flux профиль потока на призабойной поверхности
             */
            void set_flux(const Logs::RFP &flux)
            {
                set_flux(flux(to_id));
            }

            /** @brief Установить поток заданным скалярным значением.
             * @param flux_amount величина потока (положительная — в сторону пласта)
             */
            void set_flux(const RealType flux_amount)
            {
                const RealType directed_flux{flux_amount * dir};
                const_cast<StepPropertyContainer &>(verticle_flux).middleRows(std::min(from_id, to_id) + 1ll, std::abs(from_id - to_id)) =
                    directed_flux;
            }

#pragma region PRIVATE-METHODS
        private:
            /** @brief Определить знак направления потока между двумя контрольными объёмами.
             * @param from_id индекс начального контрольного объёма
             * @param to_id индекс конечного контрольного объёма
             * @return +1.0, если поток направлен вниз; -1.0, если вверх
             */
            static RealType get_dir(
                const std::ptrdiff_t from_id,
                const std::ptrdiff_t to_id)
            {
                // dir = 1.0 if the cross flow is directed downwards,
                // dir = -1.0 if the crossflow is directed upwards
                return (from_id < to_id ? 1.0 : -1.0);
            }
#pragma endregion
        };

        /** @brief Обработчик набора поперечных перетоков при наличии нескольких отверстий в колонне.
         * @details Хранит коллекцию объектов SingleCrossFlow и управляет их инициализацией
         * по координатам отверстий в колонне и номерам принимающих пластов.
         */
        struct CrossFlowsHandler
        {
            /** @brief Конструктор обработчика поперечных перетоков.
             * @param from_coords вертикальные координаты отверстий в колонне
             * @param to_layers индексы принимающих (проницаемых) пластов
             * @param some_log произвольный лог для получения сетки
             */
            CrossFlowsHandler(
                const std::vector<RealType> &from_coords,
                const std::vector<ptrdiff_t> &to_layers,
                const Logs::StepPropertyGrid &some_log)
                : cross_flow_data{
                      set_cross_flow_data(
                          some_log, from_coords, to_layers)}
            {
                // verify that the holes in the column
                // are separated by a sufficient space, e.g., min_spacing = 1 m
                auto this_coord{from_coords};
                std::sort(this_coord.begin(), this_coord.end());

                constexpr RealType min_spacing{1.0};
                for (auto i{1ull}; i < this_coord.size(); ++i)
                    assert(this_coord[i] >= this_coord[i - 1ull] + min_spacing);
            }

            /** @brief Доступ к элементу по индексу (неконстантный).
             * @param i индекс поперечного перетока
             * @return ссылка на SingleCrossFlow
             */
            SingleCrossFlow &operator[](const size_t i)
            {
                return const_cast<std::vector<SingleCrossFlow> &>(cross_flow_data)[i];
            }
            /** @brief Доступ к элементу по индексу (константный).
             * @param i индекс поперечного перетока
             * @return константная ссылка на SingleCrossFlow
             */
            const SingleCrossFlow &operator[](const size_t i) const
            {
                return cross_flow_data[i];
            }

            /** @brief Количество поперечных перетоков.
             * @return Число объектов SingleCrossFlow в коллекции
             */
            const size_t size() const
            {
                return cross_flow_data.size();
            }

            /** @brief Контейнер дескрипторов поперечных перетоков. */
            const std::vector<SingleCrossFlow> cross_flow_data;
#pragma region PRIVATE-METHODS
        private:
            /** @brief Инициализировать все поперечные перетоки нулевым потоком.
             * @param some_log произвольный лог для получения сетки
             * @param from_coords координаты отверстий в колонне
             * @param to_layers индексы принимающих пластов
             * @return вектор инициализированных объектов SingleCrossFlow
             */
            static std::vector<SingleCrossFlow> set_cross_flow_data(
                const Logs::StepPropertyGrid &some_log,
                const std::vector<RealType> &from_coords,
                const std::vector<ptrdiff_t> &to_layers)
            {
                assert(from_coords.size() == to_layers.size());

                const auto &grid{some_log.grid};

                std::vector<SingleCrossFlow> out;
                out.reserve(from_coords.size());

                for (auto i{0ull}; i < from_coords.size(); ++i)
                {
                    const auto from_cell{get_mesh_cell_id(grid, from_coords[i])};
                    const auto to_cell{get_to_cell_id(grid, to_layers[i])};
                    out.emplace_back(some_log, from_cell, to_cell, 0.0);
                }

                return out;
            }

            /** @brief Найти индекс контрольного объёма сетки, содержащего заданную координату.
             * @param grid одномерная сетка (сопряжённые узлы и узлы сетки)
             * @param from_coord вертикальная координата для поиска
             * @return индекс контрольного объёма
             */
            static std::ptrdiff_t get_mesh_cell_id(
                const Logs::StepPropertyGrid::Grid_t &grid,
                const RealType from_coord)
            {
                const auto &dual_nodes{grid.dual_nodes};

                assert(from_coord > dual_nodes(0ll));
                assert(from_coord < dual_nodes.tail<1ll>()(0ll));

                const auto it{
                    std::upper_bound(
                        dual_nodes.begin(),
                        dual_nodes.end(),
                        from_coord)};
                // idx in mesh_nodes container of the cell including the from_coord
                const auto idx{std::distance(dual_nodes.begin(), it) - 1ll};

                assert(idx >= 0ll);
                assert((dual_nodes(idx) < from_coord) && (dual_nodes(idx + 1ll) > from_coord));

                const auto &mesh_nodes{grid.mesh_nodes};
                assert(std::abs(mesh_nodes(idx) - from_coord) < (dual_nodes(idx + 1ll) - dual_nodes(idx)) / 2.0);

                return idx;
            }

            /** @brief Получить индекс контрольного объёма принимающего пласта по его порядковому номеру.
             * @param grid одномерная сетка
             * @param to_id порядковый номер принимающего пласта (индекс в сопряжённом трафарете)
             * @return индекс контрольного объёма принимающего пласта
             */
            static std::ptrdiff_t get_to_cell_id(
                const Logs::StepPropertyGrid::Grid_t &grid,
                const std::ptrdiff_t to_id)
            {
                const auto &dual_stencils{grid.dual_stencils};

                // middle coordinate of the permeable layer that
                // accepts the cross flow
                const RealType to_coord{(dual_stencils(to_id) + dual_stencils(to_id + 1ll)) / 2.0};

                return get_mesh_cell_id(grid, to_coord);
            }
#pragma endregion
        };

        /** @brief Сформировать весовой профиль WFP из профиля RFP с учётом поперечных перетоков.
         * @details Предполагается, что несколько потоков могут стартовать из одного узла скважины,
         * но каждый должен приходить в свой уникальный пласт-приёмник.
         * Это позволяет собрать WFP из RFP.
         * @param is_perforated индикатор перфорированных слоёв
         * @param RFP_w вертикальное распределение горизонтального массового потока вдоль призабойной поверхности
         * @param cross_flow_handler контейнер связей поперечных перетоков
         * @return вертикальное распределение горизонтального массового потока вдоль внутренней стенки трубы
         */
        Logs::WFP create_WFP_weights(
            const Logs::IsPerforated &is_perforated,
            const Logs::RFP &RFP_w,
            const CrossFlowsHandler &cross_flow_handler)
        {
            assert(is_perforated.size() == RFP_w.size());
            // first, account for true perforations
            StepPropertyContainer wfp_step_prop_grid{(is_perforated * RFP_w).log_vals};
            // then, account for cross-flows, if any
            for (const auto &cf : cross_flow_handler.cross_flow_data)
                wfp_step_prop_grid(cf.from_id) += RFP_w(cf.to_id);
            // total mass must conserve
            assert(wfp_step_prop_grid.sum() == RFP_w.log_vals.sum());
            
            const auto is_damaged{Logs::IsDamagedFactory::create(
                cross_flow_handler,
                is_perforated.log_vals,
                is_perforated.grid)};

            // assert flow against perforated and damaged cells
            for (auto i{0ll}; i < wfp_step_prop_grid.size(); ++i)
            {
                assert(
                    ((is_perforated(i) != is_damaged(i)) //&&
                    // (wfp_step_prop_grid(i) != 0.0)
                    ) ||
                    ((is_perforated(i) == 0.0) && (is_damaged(i) == 0.0) &&
                     (wfp_step_prop_grid(i) == 0.0)));
            }

            return Logs::WFPFactory::create_from_container<Logs::WFP>(
                wfp_step_prop_grid, is_perforated + is_damaged);
        }

        /** @brief Котейнер, хранящий все поперечные перетоки и результирующие профили потоков.
         * @details Содержит обработчик перетоков CrossFlowsHandler, а также вертикальные и радиальные
         * профили потоков в цементном зазоре, трубе и на призабойной поверхности.
         */
        struct CrossFlows
        {
            /** @brief Конструктор с явно заданным весовым профилем RFP.
             * @param from_coords вертикальные координаты отверстий в колонне
             * @param to_layers индексы принимающих пластов
             * @param rfp весовой профиль RFP (объёмный)
             * @param is_perforated индикатор перфорированных слоёв
             * @param rho_s плотность газа на поверхности, кг/м³
             * @param rho_m плотность флюида в узловой точке (при p_m, T_m), кг/м³
             * @param p_m давление в узловой точке для закона Адамова, Па
             * @param d внутренний диаметр трубы, м
             * @param f коэффициент гидравлического трения
             */
            CrossFlows(
                const std::vector<RealType> &from_coords,
                const std::vector<ptrdiff_t> &to_layers,
                const Logs::RFP_weights& rfp,
                const Logs::IsPerforated &is_perforated,
                const RealType rho_s,
                const RealType rho_m,
                const RealType p_m,
                const RealType d,
                const RealType f)
                : cross_flow_handler{
                      from_coords, to_layers, is_perforated},
                  is_perforated{is_perforated},
                  volume_rfp_w{rfp},
                  rho_s{rho_s},
                  rho_m{rho_m},
                  p_m{p_m},
                  d{d},
                  f{f}
            {
                set_flux(rfp);
            }
            /** @brief Конструктор без начального профиля RFP (потоки не установлены).
             * @param from_coords вертикальные координаты отверстий в колонне
             * @param to_layers индексы принимающих пластов
             * @param is_perforated индикатор перфорированных слоёв
             * @param rho_s плотность газа на поверхности, кг/м³
             * @param rho_m плотность флюида в узловой точке (при p_m, T_m), кг/м³
             * @param p_m давление в узловой точке для закона Адамова, Па
             * @param d внутренний диаметр трубы, м
             * @param f коэффициент гидравлического трения
             */
            CrossFlows(
                const std::vector<RealType> &from_coords,
                const std::vector<ptrdiff_t> &to_layers,
                const Logs::IsPerforated &is_perforated,
                const RealType rho_s,
                const RealType rho_m,
                const RealType p_m,
                const RealType d,
                const RealType f)
                : cross_flow_handler{
                      from_coords, to_layers, is_perforated},
                  is_perforated{is_perforated},
                  volume_rfp_w{std::nullopt},
                  rho_s{rho_s},
                  rho_m{rho_m},
                  p_m{p_m},
                  d{d},
                  f{f}
            {
            }

            /** @brief Объёмный весовой профиль RFP (опциональный, отсутствует при управлении забойным давлением). */
            const std::optional<const Logs::RFP_weights> volume_rfp_w;
            /** @brief Плотность газа на поверхности, кг/м³. */
            const RealType rho_s;
            /** @brief Плотность флюида в узловой точке Адамова, кг/м³. */
            const RealType rho_m;
            /** @brief Давление в узловой точке Адамова, Па. */
            const RealType p_m;
            /** @brief Внутренний диаметр трубы, м. */
            const RealType d;
            /** @brief Коэффициент гидравлического трения. */
            const RealType f;

            /** @brief Установить распределение вертикальных потоков в цементе
             *         и горизонтальных потоков на призабойной поверхности и стенке трубы.
             * @param RFP профиль массового потока на призабойной поверхности
             */
            void set_flux(const Logs::RFP &RFP)
            {
                // save the rfp data
                const_cast<StepPropertyContainer&>(rfp) = RFP.log_vals;
                // set the cross-flows in cement
                for (auto id{0ull}; id < cross_flow_handler.size(); ++id)
                    const_cast<CrossFlowsHandler &>(cross_flow_handler)[id].set_flux(RFP);
                // use cross-flows to set the verticle mass fluxes in cement
                const_cast<StepPropertyContainer &>(verticle_flux_in_cement) = get_cement_verticle_flux(RFP);
                // set wfp mass fluxes into the tube at its internal surface
                const_cast<StepPropertyContainer&>(wfp) = 
                    create_WFP_weights(
                        is_perforated,
                        RFP,
                        cross_flow_handler).log_vals;
                // set the verticle flux in well.
                // Incompressible flow is assumed.
                // Take Adamov equation into account
                const_cast<StepPropertyContainer&>(verticle_flux_in_well) = get_well_verticle_flux(wfp);
            }

            /** @brief Получить вертикальный поток в цементном зазоре.
             * @return контейнер вертикальных потоков в цементном кольцевом зазоре
             */
            const StepPropertyContainer get_verticle_flux() const
            {
                return verticle_flux_in_cement;
            }

            /** @brief Обработчик перетоков, хранящий связи отверстие–пласт. */
            const CrossFlowsHandler cross_flow_handler;
            /** @brief Массовый поток на призабойной поверхности (RFP). */
            const StepPropertyContainer rfp;
            /** @brief Массовый поток на внутренней стенке трубы (WFP). */
            const StepPropertyContainer wfp;
            /** @brief Вертикальный массовый поток в цементном зазоре. */
            const StepPropertyContainer verticle_flux_in_cement;
            /** @brief Вертикальный массовый поток внутри трубы скважины. */
            const StepPropertyContainer verticle_flux_in_well;

#pragma region PRIVET-METHODS
        private:
            /** @brief Вычислить суммарный вертикальный поток в цементном зазоре от всех перетоков.
             * @param RFP_w профиль массового потока на призабойной поверхности
             * @return суммарный вертикальный поток в цементном зазоре
             */
            const StepPropertyContainer get_cement_verticle_flux(
                const Logs::RFP &RFP_w) const
            {
                StepPropertyContainer out{StepPropertyContainer::Zero(RFP_w.grid.dual_nodes.rows())};
                for (auto i{0ull}; i < cross_flow_handler.size(); ++i)
                    out += cross_flow_handler[i].verticle_flux;
                return out;
            }
            
            /** @brief Вычислить вертикальный поток внутри трубы с учётом уравнения Адамова.
             * @param wfp вертикальное распределение горизонтального массового потока на внутренней стенке трубы
             * @return массовый поток (для газовой скважины) или объёмный поток (для жидкостной)
             */
            const StepPropertyContainer get_well_verticle_flux(
                StepPropertyContainer wfp) const
            {
                const RealType rate{wfp.sum()};
                StepPropertyContainer out(StepPropertyContainer::Zero(wfp.rows() + 1ll));
                std::partial_sum(wfp.cbegin(), wfp.cend(), out.begin() + 1ll, std::plus<RealType>{});
                return rate - out;
            }

            /** @brief Индикатор перфорированных слоёв (ссылка на внешний объект). */
            const Logs::IsPerforated &is_perforated;
#pragma endregion
        };
    } // CrossFlow
} // GPN