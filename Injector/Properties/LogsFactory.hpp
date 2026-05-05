/**
 * @file LogsFactory.hpp
 * @brief Фабрики создания каротажных кривых (логов) физических свойств пласта и скважины.
 * @details Содержит набор фабричных структур для построения типизированных каротажных объектов
 *          (IsPermeable, IsPerforated, IsDamaged, Permeability, Porosity, Geotherma,
 *          HydrostaticPressure, AdamovPressure, SkinFactor, ExternalPressure,
 *          HeatConductivity, SolidDensity и др.) из сырых данных и сеток.
 *          Используется совместно с Logs.hpp и Factory.hpp.
 */
#pragma once

#include <cassert>
#include <cmath>
#include <numbers>
#include <iterator>
#include <algorithm>
#include <sstream>
#include <stdexcept>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/Factory.hpp>
#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Фабрика для создания каротажного индикатора проницаемых слоёв IsPermeable.
         * @details Генерирует IsPermeable из сырого массива индикаторных значений или
         *          автоматически из сопряжённых стенсилей сетки через RawDataFactory.
         */
        struct IsPermeableFactory
        {
            /**
             * @brief Конструктор: генерирует IndIsPermeable автоматически из сопряжённых стенсилей сетки.
             * @tparam Grid_t Тип одномерной сетки.
             * @param grid Одномерная сетка; сопряжённые стенсили используются для генерации индикатора.
             */
            template <typename Grid_t>
            IsPermeableFactory(const Grid_t &grid)
                : IsPermeableFactory{
                      Logs::RawDataFactory::generate_is_permeable(
                          grid.dual_stencils),
                      grid}
            {
            }

            /**
             * @brief Конструктор из явного контейнера индикаторных значений и сетки.
             * @tparam Container_t Тип контейнера со значениями индикатора (0.0 / 1.0).
             * @tparam Grid_t Тип одномерной сетки.
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             */
            template <typename Container_t, typename Grid_t>
            IsPermeableFactory(const Container_t &is_permeable, const Grid_t &grid)
                : is_permeable{
                      create(is_permeable, grid)}
            {
            }

            /**
             * @brief Создаёт IsPermeable из контейнера значений и сетки.
             * @tparam Container_t Тип контейнера со значениями индикатора.
             * @tparam Grid_t Тип одномерной сетки.
             * @param is_permeable Контейнер значений индикатора проницаемости (0.0 / 1.0).
             * @param grid Одномерная сетка.
             * @return Типизированный индикатор проницаемых слоёв IsPermeable.
             */
            template <typename Container_t, typename Grid_t>
            static IsPermeable create(const Container_t &is_permeable, const Grid_t &grid)
            {
                return IsPermeable{
                    StepPropertyGrid{
                        StepProperty{
                            is_permeable},
                        grid}};
            }

            /**
             * @brief Возвращает значения индикатора проницаемости на узлах сетки.
             * @return Константная ссылка на вектор log_vals объекта is_permeable.
             */
            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            /** @brief Хранимый индикатор проницаемых слоёв. */
            IsPermeable is_permeable;
        };

        /**
         * @brief Фабрика для создания индикатора «призрачного» (ghost) слоя IsGhostLayer.
         * @details Призрачный слой — это проницаемый, но не перфорированный контрольный объём.
         *          IsGhostLayer вычисляется как разность IsPermeable и IsPerforated.
         */
        struct IsGhostLayerFactory
        {
            /**
             * @brief Создаёт IsGhostLayer как разность индикаторов проницаемости и перфорации.
             * @param is_permeable Индикатор проницаемых слоёв.
             * @param is_perforated Индикатор перфорированных слоёв.
             * @return Индикатор призрачных слоёв IsGhostLayer.
             */
            static IsGhostLayer create(
                const Logs::IsPermeable &is_permeable,
                const Logs::IsPerforated &is_perforated)
            {
                assert(is_perforated.size() == is_permeable.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated(i) == 0.0) ||
                        (is_perforated(i) == 1.0));
                    assert(
                        (is_perforated(i) == 0.0) ||
                        ((is_perforated(i) == 1.0) && (is_permeable(i) == 1.0)));
                }

                size_t predicate = 0ull;
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    if ((is_perforated(i) == 0.0) &&
                        (is_permeable(i) == 1.0))
                    {
                        ++predicate;
                    }
                }
                // assume one or none ghost layers
                assert(predicate <= 1ull);

                return IsGhostLayer{
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (is_permeable.log_vals - is_perforated.log_vals).eval()},
                        is_permeable.grid}};
            }
        };

        /**
         * @brief Фабрика для создания индикатора перфорированных слоёв IsPerforated.
         * @details Проверяет, что перфорированными могут быть только проницаемые контрольные объёмы
         *          и что хотя бы один слой перфорирован.
         */
        struct IsPerforatedFactory
        {
            /**
             * @brief Создаёт IsPerforated с валидацией согласованности с IsPermeable.
             * @tparam Grid_t Тип одномерной сетки.
             * @param is_perforated Контейнер значений индикатора перфорации (0.0 / 1.0).
             * @param is_permeable Контейнер значений индикатора проницаемости (0.0 / 1.0).
             * @param grid Одномерная сетка.
             * @return Типизированный индикатор перфорированных слоёв IsPerforated.
             */
            template <typename Grid_t>
            static IsPerforated create(
                const auto &is_perforated,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                assert(is_perforated.size() == is_permeable.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated[i] == 0.0) ||
                        (is_perforated[i] == 1.0));
                    assert(
                        (is_perforated[i] == 0.0) ||
                        ((is_perforated[i] == 1.0) && (is_permeable[i] == 1.0)));
                }

                // size_t predicate = 0ull;
                // for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                // {
                //     if ((is_perforated[i] == 0.0) &&
                //         (is_permeable[i] == 1.0))
                //     {
                //         ++predicate;
                //     }
                // }
                // assert(predicate <= 1ull);

                // at least one perforated layer must exist
                assert(std::any_of(is_perforated.cbegin(), is_perforated.cend(), [](const RealType v)
                                   { return v == 1.0; }));

                return IsPerforated{
                    StepPropertyGrid{
                        StepProperty{
                            is_perforated},
                        grid}};
            }

            /**
             * @brief Возвращает значения индикатора проницаемости на узлах сетки.
             * @return Константная ссылка на вектор log_vals хранимого индикатора.
             */
            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            /** @brief Хранимый индикатор перфорированных слоёв (поле названо is_permeable по историческим причинам). */
            IsPerforated is_permeable;
        };

        /**
         * @brief Фабрика для создания индикатора повреждённых слоёв IsDamaged.
         * @details Повреждённый контрольный объём — это непроницаемый объём, указанный
         *          как источник межпластового перетока в cross_flows. Перфорированные
         *          контрольные объёмы не могут быть повреждены.
         */
        struct IsDamagedFactory
        {
            /**
             * @brief Создаёт IsDamaged на основе данных о межпластовых перетоках и индикатора перфорации.
             * @tparam Grid_t Тип одномерной сетки.
             * @param cross_flows Объект с данными о межпластовых перетоках (поле cross_flow_data с from_id).
             * @param is_perforated Контейнер значений индикатора перфорации (0.0 / 1.0).
             * @param grid Одномерная сетка.
             * @return Типизированный индикатор повреждённых слоёв IsDamaged.
             */
            template <typename Grid_t>
            static IsDamaged create(
                const auto &cross_flows,
                const auto &is_perforated,
                const Grid_t &grid)
            {
                StepPropertyContainer
                    // the data and logs are assumed to be interpolated
                    // on a finer grid
                    is_damaged{StepPropertyContainer::Zero(grid.mesh_size())};

                for (const auto &cf : cross_flows.cross_flow_data)
                {
                    const auto from_id{cf.from_id};
                    if (is_perforated[from_id] == 0.0)
                        is_damaged[from_id] = 1.0;
                }

                assert(is_perforated.size() == is_damaged.size());
                for (auto i{0ll}; i < (ptrdiff_t)is_perforated.size(); ++i)
                {
                    assert(
                        (is_perforated[i] == 0.0) ||
                        (is_perforated[i] == 1.0));
                    assert(
                        (is_damaged[i] == 0.0) ||
                        (is_damaged[i] == 1.0));
                    assert(
                        ((is_perforated[i] == 0.0) && ((is_damaged[i] == 0.0) || (is_damaged[i] == 1.0))) ||
                        ((is_perforated[i] == 1.0) && (is_damaged[i] == 0.0))); // is_damaged ignores perforated cells
                }

                // at least one perforated layer is expected
                // assert(std::any_of(is_perforated.cbegin(), is_perforated.cend(), [](const RealType v)
                //                    { return v == 1.0; }));

                return IsDamaged{
                    StepPropertyGrid{
                        StepPropertyContainer{
                            is_damaged},
                        grid}};
            }

            /**
             * @brief Возвращает значения индикатора проницаемости на узлах сетки.
             * @return Константная ссылка на вектор log_vals хранимого индикатора.
             */
            const auto &is_permeable_stencils() const
            {
                return is_permeable.log_vals;
            }

            /** @brief Хранимый индикатор перфорированных слоёв (поле названо is_permeable по историческим причинам). */
            IsPerforated is_permeable;
        };

        /**
         * @brief Фабрика для создания каротажной кривой сжимаемости среды MediumCompressibility.
         * @details Создаёт MediumCompressibility с привязкой к индикатору проницаемости.
         */
        struct MediumCompressibilityFactory
        {
            /**
             * @brief Создаёт MediumCompressibility из контейнера значений сжимаемости.
             * @tparam Grid_t Тип одномерной сетки.
             * @param medium_compressibility Контейнер значений сжимаемости среды [Па⁻¹].
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             * @return Типизированная кривая сжимаемости среды MediumCompressibility.
             */
            template <typename Grid_t>
            static MediumCompressibility create(
                const auto &medium_compressibility,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            medium_compressibility},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой абсолютной проницаемости Permeability.
         * @details Создаёт Permeability с привязкой к индикатору проницаемости.
         */
        struct PermeabilityFactory
        {
            /**
             * @brief Создаёт Permeability из контейнера значений проницаемости.
             * @tparam Grid_t Тип одномерной сетки.
             * @param permeability Контейнер значений проницаемости [мД или м²].
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             * @return Типизированная кривая проницаемости Permeability.
             */
            template <typename Grid_t>
            static Permeability create(
                const auto &permeability,
                const auto &is_permeable,
                const Grid_t &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            permeability},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой пористости Porosity.
         * @details Создаёт Porosity с привязкой к индикатору проницаемости.
         */
        struct PorosityFactory
        {
            /**
             * @brief Создаёт Porosity из контейнера значений пористости.
             * @param porosity Контейнер значений пористости (0; 1].
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             * @return Типизированная кривая пористости Porosity.
             */
            static Porosity create(
                const auto &porosity,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            porosity},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой геотермической температуры Geotherma.
         * @details Поддерживает построение геотермы через интерполяцию табличных данных
         *          или задание постоянного значения по всей сетке.
         */
        struct GeothermaFactory
        {
            /**
             * @brief Создаёт Geotherma путём интерполяции табличных значений температуры на узлы сетки.
             * @param nodes Опорные координаты Z для таблицы геотермы.
             * @param vals Опорные значения температуры [К] в узлах nodes.
             * @param z_top Координата кровли скважины [м]; прибавляется к узлам сетки при интерполяции.
             * @param q_grid Одномерная сетка, на узлах которой вычисляется геотерма.
             * @return Типизированная кривая геотермы Geotherma.
             */
            static Geotherma create(
                const auto &nodes,
                const auto &vals,
                const RealType z_top,
                const auto &q_grid)
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            interpolate(
                                nodes, vals, z_top, q_grid.mesh_nodes)},
                        q_grid}};
            }

            /**
             * @brief Создаёт Geotherma с постоянной температурой по всей сетке.
             * @param val Постоянное значение температуры [К].
             * @param q_grid Одномерная сетка.
             * @return Типизированная кривая геотермы Geotherma с константным значением.
             */
            static Geotherma create(
                const RealType val,
                const auto &q_grid)
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(q_grid.mesh_nodes.size(), val),
                        q_grid}};
            }

        private:
            /**
             * @brief Интерполирует значение геотермы в одном узле методом линейной интерполяции.
             * @param nodes Вектор опорных координат (возрастающий).
             * @param vals Вектор опорных значений температуры.
             * @param q_node Координата узла, в котором вычисляется значение.
             * @param left Индекс левого опорного узла (обновляется при выходе).
             * @return Интерполированное значение температуры в точке q_node.
             */
            static RealType interpolate_node(
                const auto &nodes, const auto &vals, RealType q_node, ptrdiff_t &left)
            {
                assert(left >= 0ll);
                // iterator to the point which is above the "node" value
                const auto it = std::upper_bound(nodes.cbegin() + left, nodes.cend(), q_node);
                const ptrdiff_t dist = std::distance(nodes.cbegin(), it);
                left = dist - 1ll;
                const ptrdiff_t right{dist};

                return (vals[right] - vals[left]) / (nodes[right] - nodes[left]) * (q_node - nodes[left]) + vals[left];
            }
            /**
             * @brief Интерполирует геотерму на все узлы сетки q_nodes.
             * @param nodes Вектор опорных координат геотермы.
             * @param vals Вектор опорных значений температуры.
             * @param z_top Координата кровли; прибавляется к q_nodes перед интерполяцией.
             * @param q_nodes Узлы сетки, на которых вычисляется геотерма.
             * @return Контейнер StepPropertyContainer со значениями геотермы в узлах q_nodes.
             */
            static auto interpolate(
                const auto &nodes, const auto &vals, const RealType z_top, const auto &q_nodes)
            {
                StepPropertyContainer out(q_nodes.size());
                assert(nodes.size() >= 2ull);
                assert(nodes.front() <= q_nodes.minCoeff());
                assert(nodes.back() >= q_nodes.maxCoeff());
                for (auto i{1ull}; i < nodes.size(); ++i)
                    assert(nodes[i] > nodes[i - 1ll]);

                ptrdiff_t left{0ll};
                for (auto i{0ll}; i < q_nodes.size(); ++i)
                {
                    out(i) = interpolate_node(
                        nodes, vals, z_top + q_nodes[i], left);
                }
                return out;
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой гидростатического давления HydrostaticPressure.
         * @details Вычисляет профиль давления по уравнению гидростатики:
         *          P(z) = P_bot + ρ·g·(z − z_ref), где ρ определяется из свойств флюида.
         * @tparam Fluid_t Тип флюида; должен предоставлять поле density (скаляр или функтор (T, P) → ρ).
         * @tparam Grid_t Тип одномерной сетки по оси Z.
         */
        template <typename Fluid_t, typename Grid_t>
        struct HydrostaticPressureFactory
        {
            /**
             * @brief Конструктор фабрики гидростатического давления.
             * @param z_ref Опорная глубина (забойная точка) [м].
             * @param fluid Свойства флюида (плотность).
             * @param grid_z Одномерная сетка по оси Z.
             * @param overall_temperature Двумерное поле температуры для вычисления плотности флюида.
             * @param overall_pressure Двумерное поле давления для вычисления плотности флюида.
             */
            HydrostaticPressureFactory(
                const RealType z_ref,
                const Fluid_t &fluid,
                const Grid_t &grid_z,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure)
                : fluid{fluid},
                  grid_z{grid_z},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure}
            {
                assert(z_ref_id >= 0ll);
            }

            /** @brief Свойства флюида. */
            const Fluid_t &fluid;
            /** @brief Одномерная сетка по оси Z. */
            const Grid_t &grid_z;
            /** @brief Опорная глубина [м]. */
            const RealType z_ref;
            /** @brief Индекс узла сетки, соответствующего опорной глубине z_ref. */
            const ptrdiff_t z_ref_id;

            /**
             * @brief Создаёт каротажную кривую гидростатического давления.
             * @details Применяет формулу P(z) = P_bot + ρ_ref·g·(z − z_ref),
             *          где ρ_ref вычисляется по опорным значениям T и P.
             * @param P_bot Давление на забое (в точке z_ref) [Па].
             * @return Типизированная кривая гидростатического давления HydrostaticPressure.
             */
            HydrostaticPressure create(
                const RealType P_bot) const
            {
                const auto rho_ref{get_density_ref(P_bot)};
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (rho_ref * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot},
                        grid_z}};
            }

            /**
             * @brief Создаёт кривую давления с постоянным значением по всей сетке.
             * @param P_bot Постоянное значение давления [Па].
             * @return Типизированная кривая давления HydrostaticPressure с константным значением.
             */
            HydrostaticPressure create_const(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(grid_z.mesh_nodes.size(), P_bot),
                        grid_z}};
            }

        private:
            /** @brief Двумерное поле температуры для вычисления плотности флюида. */
            const GridNodeValues2D &overall_temperature;
            /** @brief Двумерное поле давления для вычисления плотности флюида. */
            const GridNodeValues2D &overall_pressure;

            /**
             * @brief Определяет индекс узла сетки, ближайшего снизу к опорной глубине z_ref.
             * @param z_ref Опорная глубина [м].
             * @param grid_z Одномерная сетка по оси Z.
             * @return Индекс левого узла сетки относительно z_ref.
             */
            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                                           { return v > z_ref; })};

                return std::distance(grid.begin(), it) - 1ll;
            }

            /**
             * @brief Вычисляет опорную плотность флюида в точке z_ref.
             * @details Если density — скаляр, возвращает его напрямую;
             *          иначе вычисляет через функтор с аргументами T(z_ref) и P_bot.
             * @param P_bot Давление на забое [Па].
             * @return Опорная плотность флюида [кг/м³].
             */
            RealType get_density_ref(const RealType P_bot) const
            {
                if constexpr (std::is_arithmetic_v<std::decay_t<decltype(fluid.density)>>)
                    return fluid.density;
                else
                    return fluid.density(PointTD::T{overall_temperature(z_ref_id, 0ll)}, PointTD::P{P_bot});
            }
        };

        /**
         * @brief Специализация HydrostaticPressureFactory для флюида типа PhasePropertiesJT.
         * @details PhasePropertiesJT предоставляет скалярную плотность, поэтому поля
         *          overall_temperature и overall_pressure не требуются.
         * @tparam Grid_t Тип одномерной сетки по оси Z.
         */
        template <typename Grid_t>
        struct HydrostaticPressureFactory<PhasePropertiesJT, Grid_t>
        {
            /**
             * @brief Конструктор специализированной фабрики для PhasePropertiesJT.
             * @param z_ref Опорная глубина [м].
             * @param fluid Свойства флюида типа PhasePropertiesJT.
             * @param grid_z Одномерная сетка по оси Z.
             */
            HydrostaticPressureFactory(
                const RealType z_ref,
                const PhasePropertiesJT &fluid,
                const Grid_t &grid_z)
                : fluid{fluid},
                  grid_z{grid_z},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)}
            {
                assert(z_ref_id >= 0ll);
            }

            /** @brief Свойства флюида типа PhasePropertiesJT. */
            const PhasePropertiesJT &fluid;
            /** @brief Одномерная сетка по оси Z. */
            const Grid_t &grid_z;
            /** @brief Опорная глубина [м]. */
            const RealType z_ref;
            /** @brief Индекс узла сетки, соответствующего опорной глубине z_ref. */
            const ptrdiff_t z_ref_id;

            /**
             * @brief Создаёт кривую гидростатического давления для PhasePropertiesJT.
             * @param P_bot Давление на забое [Па].
             * @return Типизированная кривая гидростатического давления HydrostaticPressure.
             */
            HydrostaticPressure create(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer{
                            (fluid.density * Gravity::value()) * (grid_z.mesh_nodes - z_ref) + P_bot},
                        grid_z}};
            }

            /**
             * @brief Создаёт кривую давления с постоянным значением для PhasePropertiesJT.
             * @param P_bot Постоянное значение давления [Па].
             * @return Типизированная кривая давления HydrostaticPressure с константным значением.
             */
            HydrostaticPressure create_const(
                const RealType P_bot) const
            {
                return {
                    StepPropertyGrid{
                        StepPropertyContainer::Constant(grid_z.mesh_nodes.size(), P_bot),
                        grid_z}};
            }

        private:
            /**
             * @brief Определяет индекс узла сетки, ближайшего снизу к опорной глубине z_ref.
             * @param z_ref Опорная глубина [м].
             * @param grid_z Одномерная сетка по оси Z.
             * @return Индекс левого узла сетки.
             */
            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                                           { return v > z_ref; })};
                return std::distance(grid.begin(), it) - 1ll;
            }
        };

        /**
         * @brief Фабрика для создания профиля давления по формуле Адамова AdamovPressure.
         * @details Выше опорной глубины z_ref применяется формула Адамова для газовых скважин;
         *          ниже — гидростатический закон. Учитывает трение через коэффициент f
         *          и диаметр скважины d.
         * @tparam Fluid_t Тип флюида (плотность как скаляр или функтор).
         * @tparam Grid_t Тип одномерной сетки по оси Z.
         */
        /**
         * @brief Исключение: давление на устье вычислить невозможно (формула Адамова).
         * @details Выбрасывается когда A·P_bot² + Q_s²·θ < 0 (подкоренное выражение
         *          формулы Адамова отрицательно). Возникает при контроле по забойному
         *          давлению или по расходу: забойное давление слишком мало либо расход
         *          слишком велик. Рекомендуется перейти на контроль по устьевому давлению (THP).
         */
        struct PhysicallyUnfeasibleRegime : public std::runtime_error
        {
            PhysicallyUnfeasibleRegime(
                const RealType z_node,
                const RealType z_ref,
                const RealType P_bot,
                const RealType Q_s,
                const RealType beta,
                const RealType alpha,
                const RealType A)
                : std::runtime_error{make_message(z_node, z_ref, P_bot, Q_s, beta, alpha, A)}
            {}

        private:
            static std::string make_message(
                const RealType z_node,
                const RealType z_ref,
                const RealType P_bot,
                const RealType Q_s,
                const RealType beta,
                const RealType alpha,
                const RealType A)
            {
                std::ostringstream oss;
                oss << "Wellhead pressure cannot be computed: "
                    << "Adamov formula gives negative P_wh^2 at z=" << z_node << " m "
                    << "(the specified bottom hole pressure is too low or the flow rate is too high). "
                    << "Condition violated: A*P_bot^2 + Q_s^2*theta < 0 "
                    << "(z_ref=" << z_ref << " m"
                    << ", P_bot=" << P_bot * 1e-5 << " bar"
                    << ", Q_s=" << Q_s << " m^3/s"
                    << ", beta/alpha=" << beta / alpha
                    << ", A=" << A << "). "
                    << "Parameters rho_m and p_m of Adamov pressure are not consistent with the \n"
                    << "bottom hole pressure and(or) surface rate.\n"
                    << "Switch to tubing head pressure control (THP) and consult \n"
                    << "the GasProducer documentation, section 'Adamov formula'.";
                return oss.str();
            }
        };

        template <typename Fluid_t, typename Grid_t>
        struct AdamovPressureFactory
        {
            /**
             * @brief Конструктор фабрики давления по Адамову.
             * @tparam CrossFlow_t Тип объекта с данными о перетоках (поле rho_s).
             * @param z_ref Опорная глубина (точка отсчёта давления) [м].
             * @param fluid Свойства флюида.
             * @param grid_z Одномерная сетка по оси Z.
             * @param overall_temperature Двумерное поле температуры.
             * @param overall_pressure Двумерное поле давления.
             * @param cross_flow Данные о перетоках (поле rho_s — стандартная плотность флюида [кг/м³]).
             * @param rho_m Средняя плотность флюида в скважине [кг/м³].
             * @param p_m Среднее давление в скважине [Па].
             * @param d Диаметр скважины [м].
             * @param f Коэффициент гидравлического трения.
             */
            template <typename CrossFlow_t>
            AdamovPressureFactory(
                const RealType z_ref,
                const Fluid_t &fluid,
                const Grid_t &grid_z,
                const GridNodeValues2D &overall_temperature,
                const GridNodeValues2D &overall_pressure,
                const CrossFlow_t &cross_flow,
                const RealType rho_m,
                const RealType p_m,
                const RealType d,
                const RealType f)
                : fluid{fluid},
                  grid_z{grid_z},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure},
                  z_ref{z_ref},
                  z_ref_id{set_z_ref_id(z_ref, grid_z)},
                  rho_s{cross_flow.rho_s},
                  alpha{rho_m * Gravity::value() / p_m},
                  beta{8.0 * f * cross_flow.rho_s * cross_flow.rho_s / (std::pow(d, 5) * std::numbers::pi * std::numbers::pi) * p_m / rho_m}
            {
                assert(z_ref_id >= 0ll);
                assert(!std::isinf(alpha) && !std::isnan(alpha));
                assert(!std::isinf(rho_m) && !std::isnan(rho_m));
                assert(!std::isinf(beta) && !std::isnan(beta));
                assert(!std::isinf(rho_s) && !std::isnan(rho_s));
                assert(!std::isinf(p_m) && !std::isnan(p_m));
            }

            /** @brief Свойства флюида. */
            const Fluid_t &fluid;
            /** @brief Одномерная сетка по оси Z. */
            const Grid_t &grid_z;
            /** @brief Опорная глубина [м]. */
            const RealType z_ref;
            /** @brief Индекс узла сетки, соответствующего опорной глубине z_ref. */
            const ptrdiff_t z_ref_id;
            /** @brief Стандартная плотность флюида (при стандартных условиях) [кг/м³]. */
            const RealType rho_s;
            /** @brief Параметр α = ρ_m·g / p_m формулы Адамова [м⁻¹]. */
            const RealType alpha;
            /** @brief Параметр β, учитывающий трение в формуле Адамова [Па·с²/(кг²·м)]. */
            const RealType beta;

            /**
             * @brief Создаёт каротажную кривую давления по формуле Адамова выше z_ref
             *        и гидростатике ниже z_ref.
             * @param P_bot Давление на забое в точке z_ref [Па].
             * @param Q_bot Массовый расход флюида в скважине в точке z_ref [кг/с].
             * @return Типизированная кривая давления AdamovPressure.
             */
            AdamovPressure create(
                const RealType P_bot,
                const RealType Q_bot) const
            {
                const auto Q_s{Q_bot / rho_s};

                const auto &z{grid_z.mesh_nodes};
                StepPropertyContainer pressure(z.size());

                for (ptrdiff_t i = 0; i < static_cast<ptrdiff_t>(z.size()); ++i)
                {
                    if (i < z_ref_id)
                    {
                        // Adamov formula: above z_ref
                        const auto dz{z[i] - z_ref};
                        const auto A{std::exp(2.0 * alpha * dz)};
                        const auto theta{(beta / alpha) * (A - 1.0)};
                        // P_bot^2 >= Q_s^2*(beta/alpha)*(1-A)/A must hold
                        if (A * P_bot * P_bot + Q_s * Q_s * theta < 0.0)
                            throw Logs::PhysicallyUnfeasibleRegime(
                                z[i], z_ref, P_bot, Q_s, beta, alpha, A);
                        pressure[i] = std::sqrt(A * P_bot * P_bot + Q_s * Q_s * theta);
                        assert(!std::isinf(pressure[i]) && !std::isnan(pressure[i]));
                    }
                    else
                    {
                        // Hydrostatic: below z_ref
                        const auto rho_hydrostatic{get_density_ref(P_bot)};
                        pressure[i] = rho_hydrostatic * Gravity::value() * (z[i] - z_ref) + P_bot;
                        assert(!std::isinf(pressure[i]) && !std::isnan(pressure[i]));
                    }
                }

                return {StepPropertyGrid{pressure, grid_z}};
            }

        private:
            /** @brief Двумерное поле температуры для вычисления опорной плотности. */
            const GridNodeValues2D &overall_temperature;
            /** @brief Двумерное поле давления для вычисления опорной плотности. */
            const GridNodeValues2D &overall_pressure;

            /**
             * @brief Определяет индекс узла сетки, ближайшего снизу к опорной глубине z_ref.
             * @param z_ref Опорная глубина [м].
             * @param grid_z Одномерная сетка по оси Z.
             * @return Индекс левого узла сетки.
             */
            static ptrdiff_t set_z_ref_id(const RealType z_ref, const Grid_t &grid_z)
            {
                const auto &grid{grid_z.dual_nodes};
                const auto it{std::find_if(grid.begin(), grid.end(), [z_ref](double v)
                                           { return v > z_ref; })};
                return std::distance(grid.begin(), it) - 1ll;
            }

            /**
             * @brief Вычисляет опорную плотность флюида в точке z_ref.
             * @param P_bot Давление на забое [Па].
             * @return Опорная плотность флюида [кг/м³].
             */
            RealType get_density_ref(const RealType P_bot) const
            {
                if constexpr (std::is_arithmetic_v<std::decay_t<decltype(fluid.density)>>)
                    return fluid.density;
                else
                    return fluid.density(PointTD::T{overall_temperature(z_ref_id, 0ll)}, PointTD::P{P_bot});
            }
        };

        namespace InternalUse
        {
            /**
             * @brief Фабрика для создания нормированных весовых коэффициентов распределения дебита RateWeights.
             * @details Используется внутри библиотеки для нормировки весов RFP и WFP.
             */
            struct RateWeightsFactory
            {
                /**
                 * @brief Создаёт RateWeights из контейнера ненормированных весов и индикатора проницаемости.
                 * @param weights Контейнер ненормированных весов по контрольным объёмам.
                 * @param is_permeable Индикатор проницаемых слоёв.
                 * @param grid Одномерная сетка.
                 * @return Нормированные весовые коэффициенты InternalUse::RateWeights.
                 */
                static InternalUse::RateWeights create(
                    const auto &weights,
                    const IsPermeable &is_permeable,
                    const auto &grid)
                {
                    return {
                        StepPropertyGrid{
                            StepProperty{
                                weights},
                            grid},
                        is_permeable};
                }
            };
        } // InternalUse

        /**
         * @brief Фабрика для создания каротажной кривой скин-фактора SkinFactor.
         * @details Создаёт SkinFactor с привязкой к индикатору проницаемости.
         */
        struct SkinFactory
        {
            /**
             * @brief Создаёт SkinFactor из контейнера значений скин-фактора.
             * @param skin Контейнер значений скин-фактора по контрольным объёмам.
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             * @return Типизированная кривая скин-фактора SkinFactor.
             */
            static SkinFactor create(
                const auto &skin,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            skin},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой пластового давления ExternalPressure.
         * @details Создаёт ExternalPressure с привязкой к индикатору проницаемости.
         */
        struct ExtPressureFactory
        {
            /**
             * @brief Создаёт ExternalPressure из контейнера значений давления.
             * @param pressure Контейнер значений пластового давления [Па].
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param grid Одномерная сетка.
             * @return Типизированная кривая пластового давления ExternalPressure.
             */
            static ExternalPressure create(
                const auto &pressure,
                const auto &is_permeable,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            pressure},
                        grid},
                    IsPermeableFactory::create(is_permeable, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажных кривых теплопроводности HeatConductivity и MediumHeatConductivity.
         * @details Поддерживает создание как из явного контейнера значений теплопроводности,
         *          так и вычисление эффективной теплопроводности среды по смесевому правилу.
         */
        struct HeatConductivityFactory
        {
            /**
             * @brief Создаёт HeatConductivity из контейнера значений теплопроводности.
             * @param heat_conductivity Контейнер значений теплопроводности [Вт/(м·К)].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая теплопроводности HeatConductivity.
             */
            static HeatConductivity create(
                const auto &heat_conductivity,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            heat_conductivity},
                        grid}};
            }

            /**
             * @brief Создаёт MediumHeatConductivity по смесевому правилу φ·λ_f + (1-φ)·λ_s.
             * @param porosity Контейнер значений пористости (0; 1].
             * @param solid_heat_conductivity Теплопроводность твёрдой фазы [Вт/(м·К)].
             * @param fluid Свойства флюида; должен содержать поле heat_conductivity.
             * @param grid Одномерная сетка.
             * @return Эффективная теплопроводность пористой среды MediumHeatConductivity.
             */
            static MediumHeatConductivity create(
                const auto &porosity,
                const auto &solid_heat_conductivity,
                const auto &fluid,
                const auto &grid)
            {
                return create(
                    porosity * fluid.heat_conductivity + (1.0 - porosity) * solid_heat_conductivity, grid);
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой плотности твёрдой фазы SolidDensity.
         */
        struct SolidDensityFactory
        {
            /**
             * @brief Создаёт SolidDensity из контейнера значений плотности.
             * @param solid_density Контейнер значений плотности твёрдой фазы [кг/м³].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая плотности твёрдой фазы SolidDensity.
             */
            static SolidDensity create(
                const auto &solid_density,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_density},
                        grid}};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой температуропроводности ThermalDiffusivity.
         * @details Температуропроводность вычисляется как λ / (ρ·c).
         */
        struct ThermalDiffusivityFactory
        {
            /**
             * @brief Создаёт ThermalDiffusivity из объёмной теплоёмкости и теплопроводности.
             * @param capacity Контейнер значений объёмной теплоёмкости [Дж/(м³·К)].
             * @param conductivity Контейнер значений теплопроводности [Вт/(м·К)].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая температуропроводности ThermalDiffusivity.
             */
            static ThermalDiffusivity create(
                const auto &capacity,
                const auto &conductivity,
                const auto &grid)
            {
                return {StepPropertyGrid{
                            StepProperty{conductivity / capacity}},
                        grid};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой удельной теплоёмкости твёрдой фазы SolidSpecificHeatCapacity.
         */
        struct SolidSpecificHeatCapacityFactory
        {
            /**
             * @brief Создаёт SolidSpecificHeatCapacity из контейнера значений удельной теплоёмкости.
             * @param solid_specific_heatcapacity Контейнер значений удельной теплоёмкости [Дж/(кг·К)].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая удельной теплоёмкости твёрдой фазы SolidSpecificHeatCapacity.
             */
            static SolidSpecificHeatCapacity create(
                const auto &solid_specific_heatcapacity,
                const auto &grid)
            {
                assert(solid_specific_heatcapacity.size() == grid.dual_stencils.dual_nodes.size() - 1ll);
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_specific_heatcapacity},
                        grid}};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой объёмной теплоёмкости твёрдой фазы SolidVolumetricHeatCapacity.
         * @details Поддерживает создание напрямую из объёмной теплоёмкости или произведения плотности на удельную теплоёмкость.
         */
        struct SolidVolumetricHeatCapacityFactory
        {
            /**
             * @brief Создаёт SolidVolumetricHeatCapacity из контейнера значений объёмной теплоёмкости.
             * @param solid_volumetric_heatcapacity Контейнер значений объёмной теплоёмкости [Дж/(м³·К)].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая объёмной теплоёмкости твёрдой фазы SolidVolumetricHeatCapacity.
             */
            static SolidVolumetricHeatCapacity create(
                const auto &solid_volumetric_heatcapacity,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            solid_volumetric_heatcapacity},
                        grid}};
            }

            /**
             * @brief Создаёт SolidVolumetricHeatCapacity из плотности и удельной теплоёмкости.
             * @details Вычисляет произведение ρ·c и передаёт в базовый конструктор.
             * @param density Контейнер значений плотности твёрдой фазы [кг/м³].
             * @param heat_capacity Контейнер значений удельной теплоёмкости твёрдой фазы [Дж/(кг·К)].
             * @param grid Одномерная сетка.
             * @return Типизированная кривая объёмной теплоёмкости твёрдой фазы SolidVolumetricHeatCapacity.
             */
            static SolidVolumetricHeatCapacity create(
                const auto &density,
                const auto &heat_capacity,
                const auto &grid)
            {
                return {
                    SolidDensityFactory::create(density, grid),
                    SolidSpecificHeatCapacityFactory::create(heat_capacity, grid)};
            }
        };

        /**
         * @brief Фабрика для создания каротажной кривой объёмной теплоёмкости среды MediumHeatVolumetricCapacity.
         * @details Поддерживает два варианта: из готовой объёмной теплоёмкости твёрдой фазы
         *          или из плотности и удельной теплоёмкости твёрдой фазы.
         */
        struct MediumHeatVolumetricCapacityFactory
        {
            /**
             * @brief Создаёт MediumHeatVolumetricCapacity по смесевому правилу φ·(ρc)_f + (1-φ)·(ρc)_s.
             * @param porosity Контейнер значений пористости (0; 1].
             * @param solid_vol_heatcapacity Объёмная теплоёмкость твёрдой фазы [Дж/(м³·К)].
             * @param fluid Свойства флюида; должен содержать поле volumetric_heat_capacity.
             * @param grid Одномерная сетка.
             * @return Объёмная теплоёмкость пористой среды MediumHeatVolumetricCapacity.
             */
            static MediumHeatVolumetricCapacity create(
                const auto &porosity,
                const auto &solid_vol_heatcapacity,
                const auto &fluid,
                const auto &grid)
            {
                return {
                    StepPropertyGrid{
                        StepProperty{
                            porosity * fluid.volumetric_heat_capacity +
                            (1.0 - porosity) * solid_vol_heatcapacity},
                        grid}};
            }

            /**
             * @brief Создаёт MediumHeatVolumetricCapacity из плотности и удельной теплоёмкости твёрдой фазы.
             * @details Вычисляет ρ_s·c_s внутри и делегирует в основной вариант create.
             * @param porosity Контейнер значений пористости (0; 1].
             * @param solid_density Контейнер значений плотности твёрдой фазы [кг/м³].
             * @param solid_heat_capacity Контейнер значений удельной теплоёмкости твёрдой фазы [Дж/(кг·К)].
             * @param fluid Свойства флюида; должен содержать поле volumetric_heat_capacity.
             * @param grid Одномерная сетка.
             * @return Объёмная теплоёмкость пористой среды MediumHeatVolumetricCapacity.
             */
            static MediumHeatVolumetricCapacity create(
                const auto &porosity,
                const auto &solid_density,
                const auto &solid_heat_capacity,
                const auto &fluid,
                const auto &grid)
            {
                return create(porosity, solid_density * solid_heat_capacity, fluid, grid);
            }
        };

        /**
         * @brief Фабрика для создания профиля притока флюида из пласта RFP из контейнера.
         * @details Принимает обобщённый тип T, производный от RFP, и создаёт его из сырого контейнера.
         */
        struct RFPFactory
        {
            /**
             * @brief Создаёт объект типа T (производного от RFP) из контейнера сырых данных.
             * @tparam T Целевой тип, конструируемый из StepPropertyGrid и IsPermeable.
             * @tparam Container_t Тип контейнера значений профиля притока.
             * @param rfp Контейнер значений профиля притока из пласта.
             * @param is_permeable Индикатор проницаемых слоёв.
             * @return Объект типа T с привязкой к индикатору проницаемости.
             */
            template <typename T, typename Container_t>
            static auto create_from_container(
                const Container_t &rfp,
                const Logs::IsPermeable &is_permeable)
            {
                return T{
                    StepPropertyGrid{{rfp}, is_permeable.grid},
                    is_permeable};
            }
        };

        /**
         * @brief Фабрика для создания профиля притока флюида из скважины WFP из контейнера.
         * @details Принимает обобщённый тип T, производный от WFP, и создаёт его из сырого контейнера.
         */
        struct WFPFactory
        {
            /**
             * @brief Создаёт объект типа T (производного от WFP) из контейнера сырых данных.
             * @tparam T Целевой тип, конструируемый из StepPropertyGrid и IsPerforated.
             * @tparam Container_t Тип контейнера значений профиля притока из скважины.
             * @param wfp Контейнер значений профиля притока из скважины.
             * @param is_perforated Индикатор перфорированных слоёв.
             * @return Объект типа T с привязкой к индикатору перфорации.
             */
            template <typename T, typename Container_t>
            static auto create_from_container(
                const Container_t &wfp,
                const Logs::IsPerforated &is_perforated)
            {
                return T{
                    StepPropertyGrid{{wfp}, is_perforated.grid},
                    is_perforated};
            }
        };

        /**
         * @brief Составная фабрика гидродинамических каротажных кривых скважины.
         * @details Наследует IsPermeableFactory и агрегирует типизированные кривые
         *          проницаемости, пористости, пластового давления и скин-фактора.
         *          Предназначена для удобного создания набора гидродинамических логов
         *          из одного вызова конструктора.
         */
        struct HydrodynamicLogsFactory : public IsPermeableFactory
        {
            /**
             * @brief Конструктор: генерирует все логи автоматически из сопряжённых стенсилей сетки.
             * @tparam Grid_t Тип одномерной сетки.
             * @param grid Одномерная сетка; индикатор и все логи генерируются через RawDataFactory.
             */
            template <typename Grid_t>
            HydrodynamicLogsFactory(const Grid_t &grid)
                : HydrodynamicLogsFactory{IsPermeableFactory{grid}, grid}
            {
            }

            /**
             * @brief Конструктор: генерирует логи из готовой IsPermeableFactory через RawDataFactory.
             * @tparam Grid_t Тип одномерной сетки.
             * @param is_permeable_factory Готовая фабрика индикатора проницаемости.
             * @param grid Одномерная сетка.
             */
            template <typename Grid_t>
            HydrodynamicLogsFactory(
                const IsPermeableFactory &is_permeable_factory,
                const Grid_t &grid)
                : HydrodynamicLogsFactory{
                      is_permeable_factory,
                      RawDataFactory::generate_porosity(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_permeability(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_ext_pressure(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      RawDataFactory::generate_skin(
                          grid.dual_stencils,
                          is_permeable_factory.is_permeable_stencils()),
                      grid}
            {
            }

            /**
             * @brief Конструктор из готовой IsPermeableFactory и явных контейнеров каждого свойства.
             * @param is_permeable_factory Готовая фабрика индикатора проницаемости.
             * @param porosity Контейнер пористости.
             * @param permeability Контейнер проницаемости.
             * @param ext_pressure Контейнер пластового давления.
             * @param skin Контейнер скин-фактора.
             * @param grid Одномерная сетка.
             */
            HydrodynamicLogsFactory(
                const IsPermeableFactory &is_permeable_factory,
                const auto &porosity,
                const auto &permeability,
                const auto &ext_pressure,
                const auto &skin,
                const auto &grid)
                : IsPermeableFactory{is_permeable_factory},
                  permeability{
                      StepPropertyGrid{
                          StepProperty{permeability},
                          grid},
                      is_permeable_factory.is_permeable},
                  porosity{
                      StepPropertyGrid{
                          StepProperty{porosity},
                          grid},
                      is_permeable_factory.is_permeable},
                  ext_pressure{
                      StepPropertyGrid{
                          StepProperty{ext_pressure},
                          grid},
                      is_permeable_factory.is_permeable},
                  skin{
                      StepPropertyGrid{
                          StepProperty{skin},
                          grid},
                      is_permeable_factory.is_permeable}
            {
            }

            /**
             * @brief Конструктор из явных контейнеров индикатора и всех гидродинамических свойств.
             * @tparam Container_t Тип контейнеров (Eigen-вектор или STL-вектор).
             * @tparam Grid_t Тип одномерной сетки.
             * @param is_permeable Контейнер значений индикатора проницаемости.
             * @param porosity Контейнер значений пористости.
             * @param permeability Контейнер значений проницаемости.
             * @param ext_pressure Контейнер значений пластового давления.
             * @param skin Контейнер значений скин-фактора.
             * @param grid Одномерная сетка.
             */
            template <typename Container_t, typename Grid_t>
            HydrodynamicLogsFactory(
                const Container_t &is_permeable,
                const Container_t &porosity,
                const Container_t &permeability,
                const Container_t &ext_pressure,
                const Container_t &skin,
                const Grid_t &grid)
                : HydrodynamicLogsFactory{
                      IsPermeableFactory{is_permeable, grid},
                      porosity, permeability, ext_pressure, skin,
                      grid}
            {
            }

            /** @brief Каротажная кривая абсолютной проницаемости пласта. */
            const Permeability permeability;
            /** @brief Каротажная кривая пористости пласта. */
            const Porosity porosity;
            /** @brief Каротажная кривая пластового давления на внешней границе. */
            const ExternalPressure ext_pressure;
            /** @brief Каротажная кривая скин-фактора скважины. */
            const SkinFactor skin;
        };

        /**
         * @brief Составная фабрика тепловых каротажных кривых скважины.
         * @details Агрегирует типизированную кривую теплопроводности HeatConductivity.
         */
        struct HeatLogsFactory
        {
            /**
             * @brief Конструктор из контейнера значений теплопроводности и сетки.
             * @tparam Container_t Тип контейнера значений теплопроводности.
             * @tparam Grid_t Тип одномерной сетки.
             * @param conductivity Контейнер значений теплопроводности [Вт/(м·К)].
             * @param grid Одномерная сетка.
             */
            template <typename Container_t, typename Grid_t>
            HeatLogsFactory(
                const Container_t &conductivity,
                const Grid_t &grid)
                : conductivity{
                      Logs::StepPropertyGrid{
                          Logs::StepProperty{
                              conductivity},
                          grid}}
            {
            }

            /** @brief Каротажная кривая теплопроводности среды. */
            const HeatConductivity conductivity;
        };
    } // Logs
} // GPN