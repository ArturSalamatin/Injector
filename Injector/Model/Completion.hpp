/**
 * @file Completion.hpp
 * @brief Структуры, описывающие конструкцию скважины (обсадная колонна, цемент, труба и т.д.)
 *        и вспомогательные классы для экструзии кольцевых слоёв по оси z.
 * @details Определяет иерархию: Ring/VarRing → ExtrudedRing → ExtrudedCasing.
 *          Поддерживает скалярные (Ring) и переменные (VarRing) геометрические параметры.
 *          ExtrudedCasing агрегирует все слои скважины (поток, труба, затрубное
 *          пространство, колонна, цемент) и предоставляет тепловые характеристики
 *          в виде массивов по оси z.
 */
#pragma once

#include <numbers>
#include <algorithm>
#include <cassert>
#include <vector>
#include <map>
#include <exception>

#include <Injector/Model/Phases/PhaseProperties.hpp>
#include <Injector/Properties/Logs.hpp>

#include <tests/includes/print_vector.hpp>
#include <tests/includes/accumulate_steps.hpp>

#pragma warning(push)
#pragma warning(disable : 4723)
namespace GPN
{
    namespace Completion
    {
        /**
         * @brief Перечисление типов материальных слоёв обсадной колонны.
         * @details Слои упорядочены от оси скважины наружу:
         *          Flow (поток), Tube (труба), Annulus (затрубное пространство),
         *          Column (обсадная колонна), Cement (цемент).
         */
        struct MaterialType
        {
            /**
             * @brief Числовые идентификаторы материальных слоёв.
             */
            enum material_type
            {
                Front = 0,    /**< Первый (ближний к оси) слой. */
                Flow = Front, /**< Слой потока флюида. */
                Tube = 1,     /**< Слой трубы. */
                Annulus = 2,  /**< Слой затрубного пространства. */
                Column = 3,   /**< Слой обсадной колонны. */
                Cement = 4,   /**< Слой цемента. */
                Back = Cement,/**< Последний (дальний от оси) слой. */
                Size = 5      /**< Полное число слоёв. */
            };
        };
        /**
         * @brief Скалярная толщина кольцевого слоя [м].
         */
        struct Thickness : public SomeProperty
        {
        };
        /**
         * @brief Скалярный внутренний радиус кольцевого слоя [м].
         */
        struct InnerRadius : public SomeProperty
        {
        };
        /**
         * @brief Скалярный внешний радиус кольцевого слоя [м].
         */
        struct OuterRadius : public SomeProperty
        {
        };
        /**
         * @brief Скалярная глубина погружения кольцевого слоя [м].
         */
        struct Depth : public SomeProperty
        {
        };

        /**
         * @brief Переменное (кусочно-постоянное) скалярное свойство, хранимое как StepProperty.
         * @details Используется для задания геометрических и теплофизических параметров
         *          слоёв скважины, изменяющихся по глубине.
         */
        struct SomePropertyVar
        {
            /** @brief Неявное преобразование к Eigen::ArrayX<RealType>. 
             * @return Массив значений. 
             */
            operator Eigen::ArrayX<RealType>() const { return value.data; }
            /** @brief Хранилище кусочно-постоянного свойства. */
            Logs::StepProperty value;
        };

        /** @brief Поэлементное произведение двух StepProperty. 
         * @return Результирующий StepProperty. 
         */
        auto operator*(const Logs::StepProperty &lhs, const Logs::StepProperty &rhs)
        {
            return Logs::StepProperty{StepPropertyContainer{lhs.data * rhs.data}};
        }
        /** @brief Поэлементное вычитание двух StepProperty. 
         * @return Результирующий StepProperty. 
         */
        auto operator-(const Logs::StepProperty &lhs, const Logs::StepProperty &rhs)
        {
            return Logs::StepProperty{StepPropertyContainer{lhs.data - rhs.data}};
        }
        /** @brief Поэлементное сложение двух StepProperty. @return Результирующий StepProperty. */
        auto operator+(const Logs::StepProperty &lhs, const Logs::StepProperty &rhs)
        {
            return Logs::StepProperty{StepPropertyContainer{lhs.data + rhs.data}};
        }
        /** @brief Умножение скаляра на StepProperty. @return Результирующий StepProperty. */
        auto operator*(RealType v, const Logs::StepProperty &rhs)
        {
            return Logs::StepProperty{StepPropertyContainer{v * rhs.data}};
        }
        /** @brief Умножение StepProperty на скаляр. @return Результирующий StepProperty. */
        auto operator*(const Logs::StepProperty &lhs, RealType v)
        {
            return v * lhs;
        }

        /**
         * @brief Переменная (кусочно-постоянная по глубине) плотность материала слоя [кг/м³].
         */
        struct Density : public SomePropertyVar
        {
        };
        /**
         * @brief Переменная удельная теплоёмкость материала слоя [Дж/(кг·К)].
         */
        struct SpecificHeatCapacity : public SomePropertyVar
        {
        };
        /**
         * @brief Переменная объёмная теплоёмкость материала слоя [Дж/(м³·К)].
         */
        struct VolumetricHeatCapacity : public SomePropertyVar
        {
        };
        /**
         * @brief Переменная теплопроводность материала слоя [Вт/(м·К)].
         */
        struct HeatConductivity : public SomePropertyVar
        {
        };

        /**
         * @brief Переменная (кусочно-постоянная по глубине) толщина кольцевого слоя [м].
         */
        struct VarThickness : public SomePropertyVar
        {
        };
        /**
         * @brief Переменный внутренний радиус кольцевого слоя [м].
         */
        struct VarInnerRadius : public SomePropertyVar
        {
        };

        /**
         * @brief Интервалы глубины для кусочно-постоянных свойств материала.
         */
        struct VarDepth : public SomePropertyVar
        {
        };

        /**
         * @brief Теплофизические свойства неподвижного материала с переменными (по глубине) параметрами.
         * @details Хранит плотность, удельную и объёмную теплоёмкость, теплопроводность
         *          в виде Eigen::ArrayX<RealType> — по одному значению на каждый узел по глубине.
         */
        struct VariableStationaryPhaseProperties
        {
            /** @brief Конструктор копирования. */
            VariableStationaryPhaseProperties(
                const VariableStationaryPhaseProperties &) = default;

            /**
             * @brief Конструктор из переменных (кусочно-постоянных) физических свойств.
             * @param density Переменная плотность по глубине.
             * @param specific_heat_capacity Переменная удельная теплоёмкость по глубине.
             * @param heat_conductivity Переменная теплопроводность по глубине.
             */
            VariableStationaryPhaseProperties(
                const Density &density,
                const SpecificHeatCapacity &specific_heat_capacity,
                const HeatConductivity &heat_conductivity) noexcept
                : density{density},
                  specific_heat_capacity{specific_heat_capacity},
                  heat_conductivity{heat_conductivity},
                  volumetric_heat_capacity{
                      (specific_heat_capacity.value *
                       density.value)
                          .data}
            {
            }

            /**
             * @brief Конструктор из скалярных (постоянных) физических свойств.
             * @details Создаёт одноэлементные массивы из единственного значения каждого свойства.
             * @param density Плотность материала [кг/м³].
             * @param specific_heat_capacity Удельная теплоёмкость [Дж/(кг·К)].
             * @param heat_conductivity Теплопроводность [Вт/(м·К)].
             */
            VariableStationaryPhaseProperties(
                const GPN::Density &density,
                const GPN::SpecificHeatCapacity &specific_heat_capacity,
                const GPN::HeatConductivity &heat_conductivity)
                : VariableStationaryPhaseProperties{
                      Density{std::vector<RealType>{density}},
                      SpecificHeatCapacity{std::vector<RealType>{specific_heat_capacity}},
                      HeatConductivity{std::vector<RealType>{heat_conductivity}}}
            {
            }

            /** @brief Массив плотностей по глубине [кг/м³]. */
            const Eigen::ArrayX<RealType> density;
            /** @brief Массив удельных теплоёмкостей по глубине [Дж/(кг·К)]. */
            const Eigen::ArrayX<RealType> specific_heat_capacity;
            /** @brief Массив коэффициентов теплопроводности по глубине [Вт/(м·К)]. */
            const Eigen::ArrayX<RealType> heat_conductivity;
            /** @brief Массив объёмных теплоёмкостей по глубине [Дж/(м³·К)]; вычисляется как density × specific_heat_capacity. */
            const Eigen::ArrayX<RealType> volumetric_heat_capacity;
        };

        /**
         * @brief Теплофизические свойства зоны потока флюида (скалярные, постоянные по глубине).
         */
        struct Flow : public StationaryPhaseProperties
        {
            using StationaryPhaseProperties::StationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства трубы (скалярные, постоянные по глубине).
         */
        struct Tube : public StationaryPhaseProperties
        {
            using StationaryPhaseProperties::StationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства затрубного пространства (скалярные, постоянные по глубине).
         */
        struct Annulus : public StationaryPhaseProperties
        {
            using StationaryPhaseProperties::StationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства обсадной колонны (скалярные, постоянные по глубине).
         */
        struct Column : public StationaryPhaseProperties
        {
            using StationaryPhaseProperties::StationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства цемента (скалярные, постоянные по глубине).
         */
        struct Cement : public StationaryPhaseProperties
        {
            using StationaryPhaseProperties::StationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства цемента с переменными (по глубине) параметрами.
         */
        struct VarCement : public VariableStationaryPhaseProperties
        {
            using VariableStationaryPhaseProperties::VariableStationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства обсадной колонны с переменными (по глубине) параметрами.
         */
        struct VarColumn : public VariableStationaryPhaseProperties
        {
            using VariableStationaryPhaseProperties::VariableStationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства затрубного пространства с переменными (по глубине) параметрами.
         */
        struct VarAnnulus : public VariableStationaryPhaseProperties
        {
            using VariableStationaryPhaseProperties::VariableStationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства трубы с переменными (по глубине) параметрами.
         */
        struct VarTube : public VariableStationaryPhaseProperties
        {
            using VariableStationaryPhaseProperties::VariableStationaryPhaseProperties;
        };

        /**
         * @brief Теплофизические свойства зоны потока с переменными (по глубине) параметрами.
         */
        struct VarFlow : public VariableStationaryPhaseProperties
        {
            using VariableStationaryPhaseProperties::VariableStationaryPhaseProperties;
        };

        /**
         * @brief Кольцевой слой скважины с постоянными по глубине параметрами без гидродинамики.
         * @details Хранит геометрию (толщину, внутренний/внешний радиус, глубину)
         *          и предвычисленные тепловые характеристики: линейную теплоёмкость,
         *          радиальную теплопроводность и интегральную вертикальную теплопроводность.
         */
        struct Ring
            : public StationaryPhaseProperties
        {
            /** @brief Тип геометрического значения (скаляр). */
            using value_type = RealType;

            /**
             * @brief Конструктор кольцевого слоя из теплофизических свойств и геометрии.
             * @tparam PhaseProperties_t Тип теплофизических свойств (должен иметь volumetric_heat_capacity, heat_conductivity).
             * @param props Теплофизические свойства материала слоя.
             * @param thickness Толщина слоя [м].
             * @param inner_radius Внутренний радиус слоя [м].
             * @param depth Глубина слоя [м].
             */
            template <typename PhaseProperties_t>
            Ring(const PhaseProperties_t &props,
                 Thickness thickness,
                 InnerRadius inner_radius,
                 Depth depth)
                : StationaryPhaseProperties{props},
                  thickness{thickness},
                  inner_radius{inner_radius},
                  outer_radius{inner_radius + thickness},
                  depth{depth},
                  max_depth{depth},
                  linear_heat_capacity{
                      linear_heat_capacity_calc(
                          inner_radius, thickness, props)},
                  radial_heat_conductivity{
                      radial_heat_conductivity_calc(
                          inner_radius, thickness, props)},
                  integral_vertical_heat_conductivity{
                      props.heat_conductivity * std::numbers::pi *
                      thickness * (thickness + 2.0 * inner_radius)}
            {
                assert(std::abs(outer_radius - inner_radius - thickness) < 1e-12);
            }

            /** @brief Толщина слоя [м]. */
            const RealType thickness;
            /** @brief Глубина слоя [м]. */
            const RealType depth;
            /** @brief Максимальная глубина слоя [м]. */
            const RealType max_depth;
            /** @brief Внутренний радиус слоя [м]. */
            const RealType inner_radius;
            /** @brief Внешний радиус слоя [м]; вычисляется как inner_radius + thickness. */
            const RealType outer_radius;

            /** @brief Линейная теплоёмкость слоя [Дж/(м·К)]. */
            const RealType linear_heat_capacity;
            /** @brief Радиальная теплопроводность слоя [Вт/К]: λ / ln(r_o/r_i). */
            const RealType radial_heat_conductivity;
            /** @brief Интегральная вертикальная теплопроводность слоя [Вт·м/К]. */
            const RealType integral_vertical_heat_conductivity;

            /**
             * @brief Площадь поперечного сечения кольцевого слоя [м²].
             * @return π × (r_o - r_i) × (r_o + r_i).
             */
            const RealType area() const
            {
                return std::numbers::pi *
                       (outer_radius - inner_radius) *
                       (outer_radius + inner_radius);
            }

        private:
            /**
             * @brief Вычисляет линейную теплоёмкость слоя.
             * @tparam PhaseProperties_t Тип теплофизических свойств.
             * @param inner_radius Внутренний радиус слоя.
             * @param thickness Толщина слоя.
             * @param props Теплофизические свойства (используется volumetric_heat_capacity).
             * @return Линейная теплоёмкость [Дж/(м·К)].
             */
            template <typename PhaseProperties_t>
            static RealType
            linear_heat_capacity_calc(
                InnerRadius inner_radius,
                Thickness thickness,
                const PhaseProperties_t &props)
            {
                return std::numbers::pi *
                       thickness * (2 * inner_radius + thickness) *
                       props.volumetric_heat_capacity;
            }

            /**
             * @brief Вычисляет радиальную теплопроводность слоя.
             * @details Если толщина равна нулю, возвращает +∞ (бесконечная проводимость).
             * @tparam PhaseProperties_t Тип теплофизических свойств.
             * @param inner_radius Внутренний радиус слоя.
             * @param thickness Толщина слоя.
             * @param props Теплофизические свойства (используется heat_conductivity).
             * @return λ / ln(r_o/r_i) [Вт/К].
             */
            template <typename PhaseProperties_t>
            static RealType
            radial_heat_conductivity_calc(
                InnerRadius inner_radius,
                Thickness thickness,
                const PhaseProperties_t &props)
            {
                if (thickness == 0.0)
                {
                    return std::numeric_limits<RealType>::infinity();
                }
                else
                {
                    const RealType temp{std::log((1.0 + (RealType)thickness / (RealType)inner_radius))};
                    return props.heat_conductivity / temp;
                }
            }
        };

        /**
         * @brief Упрощённый переменный кольцевой слой без явного радиуса.
         * @details Хранит переменные теплофизические свойства, толщину и
         *          опорные узлы глубины. Используется
         *          как базовый класс для VarRing.
         */
        struct VarRingSimple
        {
            /** @brief Тип геометрического массива (1D Eigen-массив). */
            using value_type = Eigen::ArrayX<RealType>;

            /**
             * @brief Конструктор из теплофизических свойств, переменной толщины и интервалов глубины.
             * @param props Теплофизические свойства материала (переменные по глубине).
             * @param thickness Переменная толщина слоя по глубине.
             * @param depth_intervals Интервалы глубины, определяющие смену свойств.
             */
            VarRingSimple(const VariableStationaryPhaseProperties &props,
                          const VarThickness &thickness,
                          const VarDepth &depth_intervals)
                : props{props},
                  thickness{thickness},
                  depth_stencils{depth_stencils_calc(depth_intervals)},
                  max_depth{depth_intervals.value.data.sum()}
            {
            }

            /** @brief Доступ к массиву плотности по глубине [кг/м³]. @return Константная ссылка. */
            const auto &density() const
            {
                return props.density;
            }
            /** @brief Доступ к массиву удельной теплоёмкости по глубине [Дж/(кг·К)]. @return Константная ссылка. */
            const auto &specific_heat_capacity() const
            {
                return props.specific_heat_capacity;
            }
            /** @brief Доступ к массиву объёмной теплоёмкости по глубине [Дж/(м³·К)]. @return Константная ссылка. */
            const auto &volumetric_heat_capacity() const
            {
                return props.volumetric_heat_capacity;
            }
            /** @brief Доступ к массиву теплопроводности по глубине [Вт/(м·К)]. @return Константная ссылка. */
            const auto &heat_conductivity() const
            {
                return props.heat_conductivity;
            }

            /** @brief Теплофизические свойства материала слоя (переменные по глубине). */
            const VariableStationaryPhaseProperties props;

            /** @brief Массив толщин слоя по глубине [м]. */
            const value_type thickness;
            /** @brief Накопленные стенсилы глубины (кумулятивные суммы интервалов) [м]. */
            const value_type depth_stencils;
            /** @brief Суммарная максимальная глубина слоя [м]. */
            const RealType max_depth;

        private:
            static value_type
            depth_stencils_calc(const VarDepth &depth)
            {
                const auto &data{depth.value.data};
                value_type out(1ll + data.size());
                out(0ll) = 0.0;
                for (auto i{1ll}; i < out.size(); ++i)
                    out(i) = out(i - 1ll) + data(i - 1ll);
                return out;
            }
        };

        /**
         * @brief Переменный кольцевой слой скважины с радиусами, изменяющимися по глубине.
         * @details Расширяет VarRingSimple массивами внутреннего/внешнего радиусов и
         *          предвычисленными тепловыми характеристиками по оси z.
         */
        struct VarRing : public VarRingSimple
        {
            /** @brief Тип геометрического массива (1D Eigen-массив). */
            using value_type = Eigen::ArrayX<RealType>;

            /**
             * @brief Конструктор из VarRingSimple и переменного внутреннего радиуса.
             * @param props Упрощённое описание слоя (без радиуса).
             * @param inner_radius Переменный внутренний радиус по глубине [м].
             */
            VarRing(const VarRingSimple &props,
                    const VarInnerRadius &inner_radius)
                : VarRingSimple{props},
                  inner_radius{inner_radius},
                  outer_radius{(value_type)inner_radius + (value_type)thickness},
                  linear_heat_capacity{
                      linear_heat_capacity_calc(
                          this->inner_radius, this->thickness, props.volumetric_heat_capacity())},
                  radial_heat_conductivity{
                      radial_heat_conductivity_calc(
                          this->inner_radius, this->thickness, props.heat_conductivity())},
                  integral_vertical_heat_conductivity{
                      props.heat_conductivity() *
                      std::numbers::pi *
                      (value_type)thickness * ((value_type)thickness + 2.0 * (value_type)inner_radius)},
                  real_depth{depth(props.thickness, props.depth_stencils)}
            {
                assert(assertion());
            }

            VarRing(const VariableStationaryPhaseProperties &props,
                    const VarThickness &thickness,
                    const VarInnerRadius &inner_radius,
                    const VarDepth &depth_intervals)
                : VarRing{
                      VarRingSimple{props, thickness, depth_intervals},
                      inner_radius}
            {
            }

            /** @brief Массив внутренних радиусов слоя по глубине [м]. */
            const value_type inner_radius;
            /** @brief Массив внешних радиусов слоя по глубине [м]; вычисляется как inner_radius + thickness. */
            const value_type outer_radius;

            /** @brief Реальная глубина слоя (по первому нулевому thickness или концу стенсилов) [м]. */
            const RealType real_depth;

            /** @brief Массив линейных теплоёмкостей слоя по глубине [Дж/(м·К)]. */
            const value_type linear_heat_capacity;
            /** @brief Массив радиальных теплопроводностей слоя по глубине [Вт/К]: λ/ln(r_o/r_i). */
            const value_type radial_heat_conductivity;
            /** @brief Массив интегральных вертикальных теплопроводностей по глубине [Вт·м/К]. */
            const value_type integral_vertical_heat_conductivity;

            /**
             * @brief Массив площадей поперечных сечений слоя по глубине [м²].
             * @return Eigen::ArrayX<RealType> с π × (r_o - r_i) × (r_o + r_i).
             */
            const value_type area() const
            {
                return std::numbers::pi *
                       (outer_radius - inner_radius) *
                       (outer_radius + inner_radius);
            }

        private:
            static value_type
            depth_stencils_calc(const VarDepth &depth)
            {
                const auto &data{depth.value.data};
                value_type out(1ll + data.size());
                out(0ll) = 0.0;
                for (auto i{1ll}; i < out.size(); ++i)
                    out(i) = out(i - 1ll) + data(i - 1ll);
                return out;
            }

            static value_type
            linear_heat_capacity_calc(
                const value_type &inner_radius,
                const value_type &thickness,
                const value_type &volumetric_heat_capacity)
            {
                return (std::numbers::pi *
                        thickness * (2.0 * inner_radius + thickness) *
                        volumetric_heat_capacity);
            }

            static value_type
            radial_heat_conductivity_calc(
                const value_type &inner_radius,
                const value_type &thickness,
                const value_type &heat_conductivity)
            {
                Eigen::ArrayX<RealType> out(thickness.size());
                for (auto idx{0ll}; idx < out.size(); ++idx)

                    if (thickness(idx) == 0.0)
                    {
                        out[idx] = std::numeric_limits<RealType>::infinity();
                    }
                    else
                    {
                        const RealType temp{std::log(1.0 + (RealType)thickness(idx) / (RealType)inner_radius(idx))};
                        out[idx] = heat_conductivity(idx) / temp;
                    }

                return out;
            }

            static RealType depth(
                const value_type &thickness,
                const value_type &depth_stencils)
            {
                const auto it = std::find(thickness.cbegin(), thickness.cend(), 0.0);
                if (it == thickness.cend())
                    return depth_stencils.tail(1ll)(0ll);
                else
                {
                    const ptrdiff_t dist{std::distance(thickness.cbegin(), it)};
                    return depth_stencils(dist);
                }
            }

            bool assertion()
            {
                const value_type temp{
                    (outer_radius - inner_radius - thickness)};

                return std::all_of(
                    temp.cbegin(), temp.cend(),
                    [](RealType v)
                    { return std::abs(v) < 1e-12; });
            }
        };

        /**
         * @brief Фабрика для создания объектов VarRing с интерполяцией по узлам z-сетки.
         * @details Проецирует покусочно-постоянные свойства слоёв (колонна, труба,
         *          затрубное пространство, цемент, поток) на узлы заданной z-сетки.
         */
        struct FactoryVarRing
        {
            /**
             * @brief Создаёт VarRing для обсадной колонны, спроецированный на z-сетку.
             * @param column Исходный VarRing обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return VarRing с массивами свойств по узлам z-сетки.
             */
            static VarRing create_column(
                const VarRing &column,
                const auto &grid_z)
            {
                using namespace std;

                vector<RealType>
                    density, specific_heat_capacity, heat_conductivity, outer_radius, inner_radius;
                density.reserve(grid_z.mesh_size());
                specific_heat_capacity.reserve(grid_z.mesh_size());
                heat_conductivity.reserve(grid_z.mesh_size());
                outer_radius.reserve(grid_z.mesh_size());
                inner_radius.reserve(grid_z.mesh_size());

                assert(column.max_depth >= grid_z.mesh_nodes.tail(1ll)(0ll));

                for (auto id{0ll}, depth_id{1ll}; id < grid_z.mesh_size(); ++id)
                {
                    if (grid_z.mesh_nodes(id) > column.depth_stencils(depth_id))
                        ++depth_id;
                    if (grid_z.mesh_nodes(id) > column.depth_stencils(depth_id))
                        throw std::logic_error(
                            "Column physical properties discretization is "
                            "higher than the discretization of z-axis grid.");

                    density.push_back(
                        column.density()(depth_id - 1ll));
                    specific_heat_capacity.push_back(
                        column.specific_heat_capacity()(depth_id - 1ll));
                    heat_conductivity.push_back(
                        column.heat_conductivity()(depth_id - 1ll));

                    outer_radius.push_back(
                        column.outer_radius(depth_id - 1ll));
                    inner_radius.push_back(
                        column.inner_radius(depth_id - 1ll));
                }

                for (auto id{0ull}; id < outer_radius.size(); ++id)
                    assert(outer_radius[id] > inner_radius[id]);

                vector<RealType> thickness(outer_radius.size());
                std::transform(
                    outer_radius.cbegin(), outer_radius.cend(),
                    inner_radius.cbegin(), thickness.begin(),
                    [](auto a, auto b)
                    { return a - b; });

                return VarRing{
                    VarRingSimple{
                        VarColumn{
                            Completion::Density{density},
                            Completion::SpecificHeatCapacity{specific_heat_capacity},
                            Completion::HeatConductivity{heat_conductivity}},
                        Completion::VarThickness{thickness},
                        Completion::VarDepth{grid_z.dual_steps}},
                    Completion::VarInnerRadius{inner_radius}};
            }

            /**
             * @brief Создаёт VarRing для трубы, спроецированный на z-сетку.
             * @details Ниже глубины трубы свойства экстраполируются последним набором значений;
             *          внутренний и внешний радиусы ниже трубы совпадают с inner_radius колонны.
             * @param tube Исходный VarRing трубы.
             * @param column VarRing обсадной колонны (для задания радиуса ниже трубы).
             * @param grid_z Одномерная z-сетка скважины.
             * @return VarRing с массивами свойств по узлам z-сетки.
             */
            static VarRing create_tube(
                const VarRing &tube,
                const VarRing &column,
                const auto &grid_z)
            {
                using namespace std;

                assert(grid_z.mesh_back() > tube.max_depth);

                vector<RealType>
                    density, specific_heat_capacity, heat_conductivity,
                    outer_radius, inner_radius;
                density.reserve(grid_z.mesh_size());
                specific_heat_capacity.reserve(grid_z.mesh_size());
                heat_conductivity.reserve(grid_z.mesh_size());
                outer_radius.reserve(grid_z.mesh_size());
                inner_radius.reserve(grid_z.mesh_size());

                auto id{0ll};
                for (
                    auto depth_id{1ll};
                    (id < grid_z.mesh_size()) &&
                    (grid_z.mesh_nodes(id) < tube.max_depth);
                    ++id)
                {
                    if (grid_z.mesh_nodes(id) > tube.depth_stencils(depth_id))
                        ++depth_id;
                    if (grid_z.mesh_nodes(id) > tube.depth_stencils(depth_id))
                        throw std::logic_error(
                            "Tube physical properties discretization is "
                            "higher than the discretization of z-axis grid.");

                    density.push_back(
                        tube.density()(depth_id - 1ll));
                    specific_heat_capacity.push_back(
                        tube.specific_heat_capacity()(depth_id - 1ll));
                    heat_conductivity.push_back(
                        tube.heat_conductivity()(depth_id - 1ll));

                    outer_radius.push_back(
                        tube.outer_radius(depth_id - 1ll));
                    inner_radius.push_back(
                        tube.inner_radius(depth_id - 1ll));
                }
                // extrapolate tube physical properties
                // below tube length
                // with the last set of (density; capacity; conductivity) annulus values
                auto depth_id{1ll};
                while (column.depth_stencils(depth_id) < grid_z.mesh_nodes(id))
                    ++depth_id;

                for (; id < grid_z.mesh_size(); ++id)
                {
                    density.push_back(
                        tube.density().tail(1ll)(0ll));
                    specific_heat_capacity.push_back(
                        tube.specific_heat_capacity().tail(1ll)(0ll));
                    heat_conductivity.push_back(
                        tube.heat_conductivity().tail(1ll)(0ll));

                    if (grid_z.mesh_nodes(id) > column.depth_stencils(depth_id))
                        ++depth_id;
                    if (grid_z.mesh_nodes(id) > column.depth_stencils(depth_id))
                        throw std::logic_error(
                            "Column physical properties discretization is "
                            "higher than the discretization of z-axis grid.");

                    outer_radius.push_back(
                        column.inner_radius(depth_id - 1ll));
                    inner_radius.push_back(
                        column.inner_radius(depth_id - 1ll));
                }
                for (auto id{0ull}; id < outer_radius.size(); ++id)
                {
                    if (grid_z.mesh_nodes(id) < tube.max_depth)
                        assert(outer_radius[id] > inner_radius[id]);
                    else
                        assert(outer_radius[id] == inner_radius[id]);
                }

                vector<RealType> thickness(outer_radius.size());
                std::transform(
                    outer_radius.cbegin(), outer_radius.cend(),
                    inner_radius.cbegin(), thickness.begin(),
                    [](auto a, auto b)
                    { return a - b; });

                return VarRing{
                    VarRingSimple{
                        VarTube{
                            Completion::Density{density},
                            Completion::SpecificHeatCapacity{specific_heat_capacity},
                            Completion::HeatConductivity{heat_conductivity}},
                        Completion::VarThickness{thickness},
                        Completion::VarDepth{grid_z.dual_steps}},
                    Completion::VarInnerRadius{inner_radius}};
            }

            /**
             * @brief Создаёт VarRing для зоны потока (от оси до внутреннего радиуса трубы).
             * @param flow_ring_props Скалярные теплофизические свойства зоны потока.
             * @param tube VarRing трубы (задаёт внешний радиус зоны потока).
             * @param column VarRing обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return VarRing с массивами свойств по узлам z-сетки.
             */
            static VarRing create_flow(
                const Flow &flow_ring_props,
                const VarRing &tube,
                const VarRing &column,
                const auto &grid_z)
            {
                using namespace std;

                vector<RealType>
                    density, specific_heat_capacity, heat_conductivity,
                    inner_radius, outer_radius;
                density.reserve(grid_z.mesh_size());
                specific_heat_capacity.reserve(grid_z.mesh_size());
                heat_conductivity.reserve(grid_z.mesh_size());
                inner_radius.reserve(grid_z.mesh_size());
                outer_radius.reserve(grid_z.mesh_size());

                assert(tube.depth_stencils.size() > 1ll);
                assert(column.depth_stencils.size() > 1ll);

                assert(grid_z.mesh_back() < column.max_depth);

                for (auto id{0ll}; id < grid_z.mesh_size(); ++id)
                {
                    density.push_back(flow_ring_props.density);
                    specific_heat_capacity.push_back(flow_ring_props.specific_heat_capacity);
                    heat_conductivity.push_back(flow_ring_props.heat_conductivity);
                    inner_radius.push_back(0.0);
                    outer_radius.push_back(tube.inner_radius(id));
                }

                for (auto id{0ull}; id < outer_radius.size(); ++id)
                    assert(outer_radius[id] > inner_radius[id]);

                vector<RealType> thickness(outer_radius.size());
                std::transform(
                    outer_radius.cbegin(), outer_radius.cend(),
                    inner_radius.cbegin(), thickness.begin(),
                    [](auto a, auto b)
                    { return a - b; });

                return VarRing{
                    VarRingSimple{
                        VarFlow{
                            Completion::Density{density},
                            Completion::SpecificHeatCapacity{specific_heat_capacity},
                            Completion::HeatConductivity{heat_conductivity}},
                        Completion::VarThickness{thickness},
                        Completion::VarDepth{grid_z.dual_steps}},
                    Completion::VarInnerRadius{inner_radius}};
            }

            /**
             * @brief Создаёт VarRing для затрубного пространства.
             * @details Внутренний радиус совпадает с outer_radius трубы, внешний — с inner_radius колонны.
             * @param annulus_ring_props Переменные теплофизические свойства затрубного пространства.
             * @param depth_intervals Интервалы глубины для затрубного пространства.
             * @param tube VarRing трубы.
             * @param column VarRing обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return VarRing с массивами свойств по узлам z-сетки.
             */
            static VarRing create_annulus(
                const VarAnnulus &annulus_ring_props,
                const Eigen::ArrayX<RealType> &depth_intervals,
                const VarRing &tube,
                const VarRing &column,
                const auto &grid_z)
            {
                using namespace std;

                assert(tube.depth_stencils.size() > 1ll);
                assert(column.depth_stencils.size() > 1ll);

                const auto depth_stencils = accumulate_steps(depth_intervals);

                assert(depth_stencils.back() < tube.max_depth);

#pragma region SET-PHYSICAL-PROPERTIES
                vector<RealType>
                    density, specific_heat_capacity, heat_conductivity;
                density.reserve(grid_z.mesh_size());
                specific_heat_capacity.reserve(grid_z.mesh_size());
                heat_conductivity.reserve(grid_z.mesh_size());

                {
                    auto id{0ll};
                    for (
                        auto depth_id{1ll};
                        (id < grid_z.mesh_size()) &&
                        (grid_z.mesh_nodes(id) < depth_stencils.back());
                        ++id)
                    {
                        if (grid_z.mesh_nodes(id) > depth_stencils[depth_id])
                            ++depth_id;

                        if (grid_z.mesh_nodes(id) > depth_stencils[depth_id])
                            throw std::logic_error(
                                "Annulus physical properties discretization is "
                                "higher than the discretization of z-axis grid.");

                        density.push_back(
                            annulus_ring_props.density(depth_id - 1ll));
                        specific_heat_capacity.push_back(
                            annulus_ring_props.specific_heat_capacity(depth_id - 1ll));
                        heat_conductivity.push_back(
                            annulus_ring_props.heat_conductivity(depth_id - 1ll));
                    }

                    // extrapolate annulus physical properties
                    // below tube length
                    // with the last set of (density; capacity; conductivity) annulus values
                    for (; id < grid_z.mesh_size(); ++id)
                    {
                        density.push_back(
                            annulus_ring_props.density.tail(1ll)(0ll));
                        specific_heat_capacity.push_back(
                            annulus_ring_props.specific_heat_capacity.tail(1ll)(0ll));
                        heat_conductivity.push_back(
                            annulus_ring_props.heat_conductivity.tail(1ll)(0ll));
                    }
                    assert(density.size() == grid_z.mesh_size());
                    assert(specific_heat_capacity.size() == grid_z.mesh_size());
                    assert(heat_conductivity.size() == grid_z.mesh_size());
                }
#pragma endregion
#pragma region SET-INNER-OUTER-RADII
                vector<RealType> inner_radius, outer_radius;
                inner_radius.reserve(grid_z.mesh_size());
                outer_radius.reserve(grid_z.mesh_size());
                for (auto id{0ll}; id < grid_z.mesh_size(); ++id)
                {
                    inner_radius.push_back(
                        tube.outer_radius(id));
                    outer_radius.push_back(
                        column.inner_radius(id));
                }

                assert(inner_radius.size() == grid_z.mesh_size());
#pragma endregion

                vector<RealType> thickness(outer_radius.size());
                std::transform(
                    outer_radius.cbegin(), outer_radius.cend(),
                    inner_radius.cbegin(), thickness.begin(),
                    [](auto a, auto b)
                    { return a - b; });

                for (auto id{0ll}; id < grid_z.mesh_size(); ++id)
                {
                    if (depth_stencils.back() > grid_z.mesh_nodes(id))
                        assert(outer_radius[id] > inner_radius[id]);
                    else
                        assert(outer_radius[id] == inner_radius[id]);
                }

                return VarRing{
                    VarRingSimple{
                        VarAnnulus{
                            Completion::Density{density},
                            Completion::SpecificHeatCapacity{specific_heat_capacity},
                            Completion::HeatConductivity{heat_conductivity}},
                        Completion::VarThickness{thickness},
                        Completion::VarDepth{grid_z.dual_steps}},
                    Completion::VarInnerRadius{inner_radius}};
            }

            /**
             * @brief Создаёт VarRing для цементного кольца.
             * @details Внутренний радиус совпадает с outer_radius обсадной колонны.
             * @param cement Упрощённое описание цементного кольца (без радиуса).
             * @param column VarRing обсадной колонны.
             * @param grid_z Одномерная z-сетка скважины.
             * @return VarRing с массивами свойств по узлам z-сетки.
             */
            static VarRing create_cement(
                const VarRingSimple &cement,
                const VarRing &column,
                const auto &grid_z)
            {
                using namespace std;

                const auto &depth_stencils{cement.depth_stencils};

                vector<RealType>
                    density, specific_heat_capacity, heat_conductivity,
                    inner_radius, thickness;
                const auto size{grid_z.mesh_size()};
                density.reserve(size);
                specific_heat_capacity.reserve(size);
                heat_conductivity.reserve(size);
                thickness.reserve(size);
                inner_radius.reserve(size);

                for (auto id{0ll}, depth_id{1ll}; id < grid_z.mesh_size(); ++id)
                {
                    if (grid_z.mesh_nodes(id) > cement.depth_stencils(depth_id))
                        ++depth_id;
                    if (grid_z.mesh_nodes(id) > cement.depth_stencils(depth_id))
                        // Условие возникновения:
                        // шаг сетки по z (grid_z) крупнее, чем расстояние между соседними стенсилами цемента.
                        // То есть один узел сетки "перескакивает" через целый интервал [depth_stencils(depth_id), depth_stencils(depth_id+1)],
                        // и алгоритм не может однозначно сопоставить узел с интервалом свойств.
                        // Иными словами: дискретизация оси z грубее, чем дискретизация физических свойств цемента по глубине.
                        throw std::logic_error(
                            "The descritization of cement physical properties is "
                            "higher than the discretization of z-axis grid.");

                    density.push_back(
                        cement.density()(depth_id - 1ll));
                    specific_heat_capacity.push_back(
                        cement.specific_heat_capacity()(depth_id - 1ll));
                    heat_conductivity.push_back(
                        cement.heat_conductivity()(depth_id - 1ll));

                    inner_radius.push_back(
                        column.outer_radius(id));
                    thickness.push_back(
                        cement.thickness(depth_id - 1ll));
                }

                for (auto id{0ull}; id < thickness.size(); ++id)
                    assert(thickness[id] > 0.0);

                return VarRing{
                    VarRingSimple{
                        VarCement{
                            Completion::Density{density},
                            Completion::SpecificHeatCapacity{specific_heat_capacity},
                            Completion::HeatConductivity{heat_conductivity}},
                        Completion::VarThickness{thickness},
                        Completion::VarDepth{grid_z.dual_steps}},
                    Completion::VarInnerRadius{inner_radius}};
            }
        };

        /**
         * @brief Тег-обёртка кольцевого слоя, идентифицирующая его как зону потока.
         * @tparam Ring_t Базовый тип кольцевого слоя (Ring или VarRing).
         */
        template <typename Ring_t>
        struct FlowRing : public Ring_t
        {
            using Ring_t::Ring_t;
            /** @brief Конструктор копирования из Ring_t. */
            FlowRing(const Ring_t &r) : Ring_t{r} {}
        };
        /**
         * @brief Тег-обёртка кольцевого слоя, идентифицирующая его как трубу.
         * @tparam Ring_t Базовый тип кольцевого слоя.
         */
        template <typename Ring_t>
        struct TubeRing : public Ring_t
        {
            using Ring_t::Ring_t;
            /** @brief Конструктор копирования из Ring_t. */
            TubeRing(const Ring_t &r) : Ring_t{r} {}
        };
        /**
         * @brief Тег-обёртка кольцевого слоя, идентифицирующая его как затрубное пространство.
         * @tparam Ring_t Базовый тип кольцевого слоя.
         */
        template <typename Ring_t>
        struct AnnulusRing : public Ring_t
        {
            using Ring_t::Ring_t;
            /** @brief Конструктор копирования из Ring_t. */
            AnnulusRing(const Ring_t &r) : Ring_t{r} {}
        };
        /**
         * @brief Тег-обёртка кольцевого слоя, идентифицирующая его как обсадную колонну.
         * @tparam Ring_t Базовый тип кольцевого слоя.
         */
        template <typename Ring_t>
        struct ColumnRing : public Ring_t
        {
            using Ring_t::Ring_t;
            /** @brief Конструктор копирования из Ring_t. */
            ColumnRing(const Ring_t &r) : Ring_t{r} {}
        };
        /**
         * @brief Тег-обёртка кольцевого слоя, идентифицирующая его как цементный слой.
         * @tparam Ring_t Базовый тип кольцевого слоя.
         */
        template <typename Ring_t>
        struct CementRing : public Ring_t
        {
            using Ring_t::Ring_t;
            /** @brief Конструктор копирования из Ring_t. */
            CementRing(const Ring_t &r) : Ring_t{r} {}
        };

        /**
         * @brief Проверяет плотное (без зазора) примыкание двух скалярных радиусов.
         * @param lhs Внутренний радиус внешнего слоя [м].
         * @param rhs Внешний радиус внутреннего слоя [м].
         * @return true, если |lhs - rhs| < 1e-12.
         */
        bool is_tight_casing(
            const RealType lhs,
            const RealType rhs)
        {
            return std::abs(lhs - rhs) < 1e-12;
        }
        bool is_tight_casing(
            const Eigen::ArrayX<RealType> &lhs,
            const Eigen::ArrayX<RealType> &rhs)
        {
            assert(lhs.size() == rhs.size());

            const Eigen::ArrayX<RealType> temp{(lhs - rhs).abs()};
            return std::all_of(temp.cbegin(), temp.cend(), [](RealType v)
                               { return v < 1e-12; });
        }

        /**
         * @brief Проверяет, что скалярное значение строго положительно.
         * @param v Проверяемое значение.
         * @return true, если v > 0.
         */
        bool is_positive(const RealType v)
        {
            return v > 0.0;
        }
        /**
         * @brief Проверяет, что все элементы массива строго положительны.
         * @param v Проверяемый массив.
         * @return true, если все элементы > 0.
         */
        bool is_positive(const Eigen::ArrayX<RealType> &v)
        {
            return std::all_of(v.cbegin(), v.cend(), [](RealType v)
                               { return v > 0.0; });
        }

        /**
         * @brief Проверяет, что скалярное значение является NaN.
         * @param v Проверяемое значение.
         * @return true, если v == NaN.
         */
        bool is_nan(const RealType v)
        {
            return std::isnan(v);
        }
        /**
         * @brief Проверяет, что хотя бы один элемент массива является NaN.
         * @param v Проверяемый массив.
         * @return true, если найден хотя бы один NaN.
         */
        bool is_nan(const Eigen::ArrayX<RealType> &v)
        {
            return std::any_of(v.cbegin(), v.cend(), [](const RealType v)
                               { return std::isnan(v); });
        }

        /**
         * @brief Модель обсадной колонны скважины как набора кольцевых слоёв.
         * @details Хранит кольцевые слои (поток, труба, затрубное пространство,
         *          колонна, цемент) в виде map по типу материала. Обеспечивает
         *          доступ к агрегированным тепловым характеристикам: радиальная
         *          и вертикальная теплопроводность, объёмная теплоёмкость обсадки и цемента.
         * @tparam Ring_t Тип кольцевого слоя (Ring или VarRing).
         */
        template <typename Ring_t>
        struct Casing
        {
            /** @brief Тип геометрического значения, определяемый типом кольца. */
            using value_type = Ring_t::value_type;
            /**
             * @brief Конструктор из словаря кольцевых слоёв.
             * @details Проверяет плотное примыкание соседних слоёв (is_tight_casing).
             * @param completion Карта: тип материала → кольцевой слой.
             */
            Casing(const std::map<MaterialType::material_type, Ring_t> &completion)
                : sandwich{completion},
                  sandface_radius{sandwich.at(MaterialType::Back).outer_radius},
                  flow_radius{sandwich.at(MaterialType::Front).outer_radius},
                  column_outer_radius{sandwich.at(MaterialType::Column).outer_radius}
            {
                for (ptrdiff_t i{MaterialType::Tube}; i <= MaterialType::Cement; ++i)
                    assert(
                        is_tight_casing(
                            sandwich.at((MaterialType::material_type)i).inner_radius,
                            sandwich.at((MaterialType::material_type)(i - 1ll)).outer_radius));
            }

            const std::map<MaterialType::material_type, Ring_t> sandwich;
            /** @brief Внешний радиус цемента (призабойная поверхность). */
            const value_type sandface_radius;
            /** @brief Внешний радиус обсадной колонны. */
            const value_type column_outer_radius;
            /** @brief Внешний радиус зоны потока (внутренний радиус трубы). */
            const value_type flow_radius;

            const auto &back() const { return sandwich.at(MaterialType::Back); }
            const auto &front() const { return sandwich.at(MaterialType::Front); }

            /** @brief Доступ к слою потока (псевдоним front()). @return Константная ссылка на слой. */
            const auto &flow() const { return front(); }

            /**
             * @brief Доступ к кольцевому слою по типу материала.
             * @param i Идентификатор материального слоя (MaterialType::material_type).
             * @return Константная ссылка на кольцевой слой.
             */
            const auto &operator[](auto i) const
            {
                return sandwich.at((MaterialType::material_type)i);
            }

            /**
             * @brief Объёмная теплоёмкость обсадки (труба + затрубное + колонна) [Дж/(м³·К)].
             * @details Суммирует линейные теплоёмкости слоёв Tube..Column и делит на площадь обсадки.
             * @return Значение объёмной теплоёмкости.
             */
            const value_type casing_volumetric_heat_capacity() const
            {
                // exclude "flow" at "i = 0" from summation!
                const auto start{MaterialType::Tube};
                value_type C{sandwich[start].linear_heat_capacity};
                for (ptrdiff_t i{start + 1}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich.at(i);
                    C += m.linear_heat_capacity;
                }
                C /= casing_area();
                return C;
            }

            /**
             * @brief Объёмная теплоёмкость цементного кольца [Дж/(м³·К)].
             * @return Линейная теплоёмкость цемента / площадь цемента.
             */
            const value_type cement_volumetric_heat_capacity() const
            {
                return sandwich.at(MaterialType::Cement).linear_heat_capacity / cement_area();
            }

            /**
             * @brief Интегральная радиальная теплопроводность обсадки (Tube..Column) [Вт/К].
             * @details Вычисляется как обратная сумма сопротивлений (последовательное соединение).
             */
            const value_type integral_casing_radial_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                const auto start{MaterialType::Tube};
                value_type L{sandwich.at(start).radial_heat_conductivity};
                for (ptrdiff_t i{start + 1}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich.at(i);
                    L += 1.0 / m.radial_heat_conductivity;
                }
                assert(is_positive(L));
                assert(!is_nan(L));
                return 1.0 / L;
            }

            /**
             * @brief Интегральная вертикальная теплопроводность обсадки (Tube..Column) [Вт/К].
             * @return Сумма вертикальных теплопроводностей слоёв Tube..Column, нормированная на площадь обсадки.
             */
            const value_type integral_vertical_casing_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                const auto start{MaterialType::Tube};
                value_type L{sandwich.at(start).integral_vertical_heat_conductivity};
                for (ptrdiff_t i{start + 1}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich.at(i);
                    L += m.integral_vertical_heat_conductivity;
                }
                assert(is_positive(L));
                assert(!is_nan(L));
                return L / casing_area();
            }

            /**
             * @brief Интегральная вертикальная теплопроводность цементного кольца [Вт/К].
             * @return Интегральная вертикальная теплопроводность цемента / площадь цемента.
             */
            const value_type integral_vertical_cement_heat_conductivity() const
            {
                return sandwich.at(MaterialType::Cement).integral_vertical_heat_conductivity / cement_area();
            }

            /**
             * @brief Суммарная площадь поперечного сечения (обсадка + цемент) [м²].
             * @return cement_area() + casing_area().
             */
            const value_type area() const
            {
                const value_type out{cement_area() + casing_area()};
                return out;
            }

            /**
             * @brief Площадь поперечного сечения цементного кольца [м²].
             * @return π × thickness_цемента × (r_o + r_i)_цемента.
             */
            const value_type cement_area() const
            {
                const value_type out{std::numbers::pi *
                                     (sandwich.at(MaterialType::Cement).thickness) *
                                     (sandwich.at(MaterialType::Cement).outer_radius + sandwich.at(MaterialType::Cement).inner_radius)};
                assert(is_positive(out));
                return out;
            }

            /**
             * @brief Площадь поперечного сечения обсадки (Tube..Column) [м²].
             * @return π × (r_o_колонны - r_i_трубы) × (r_o_колонны + r_i_трубы).
             */
            const value_type casing_area() const
            {
                const value_type out{std::numbers::pi *
                                     (sandwich.at(MaterialType::Column).outer_radius - sandwich.at(MaterialType::Tube).inner_radius) *
                                     (sandwich.at(MaterialType::Column).outer_radius + sandwich.at(MaterialType::Tube).inner_radius)};
                assert(is_positive(out));
                return out;
            }

        private:
            /** @brief Возвращает число слоёв в обсадной колонне. @return Количество слоёв. */
            const size_t size() const
            {
                return sandwich.size();
            }
        };

        /**
         * @brief Кольцевой слой скважины, экструдированный на равномерную z-сетку.
         * @details Принимает VarRing и предвычисляет тепловые характеристики
         *          (линейную теплоёмкость, радиальную и вертикальную теплопроводность)
         *          в виде Eigen::ArrayX<RealType> по узлам z-сетки.
         */
        struct ExtrudedRing : public VarRing
        {
            ExtrudedRing(
                const VarRing &props)
                : VarRing{props},
                  linear_heat_capacity{
                      linear_heat_capacity_calc(
                          props.inner_radius, props.thickness, props)},
                  radial_heat_conductivity{
                      radial_heat_conductivity_calc(
                          props.inner_radius, props.thickness, props)},
                  integral_vertical_heat_conductivity{
                      props.heat_conductivity() * std::numbers::pi *
                      props.thickness * (props.thickness + 2.0 * props.inner_radius)}
            {
                for (auto id{0ll}; id < thickness.size(); ++id)
                    assert(std::abs(outer_radius(id) - inner_radius(id) - thickness(id)) < 1e-12);
            }

            using value_type = Eigen::ArrayX<RealType>;
            // c
            const Eigen::ArrayX<RealType> linear_heat_capacity;
            // lambda/log(r_o/r_i)
            const Eigen::ArrayX<RealType> radial_heat_conductivity;
            const Eigen::ArrayX<RealType> integral_vertical_heat_conductivity;

            const Eigen::ArrayX<RealType> area() const
            {
                return std::numbers::pi *
                       (outer_radius - inner_radius) *
                       (outer_radius + inner_radius);
            }

        private:
            template <typename PhaseProperties_t>
            static value_type
            linear_heat_capacity_calc(
                const auto &inner_radius,
                const auto &thickness,
                const PhaseProperties_t &props)
            {
                return std::numbers::pi *
                       thickness * (2 * inner_radius + thickness) *
                       props.volumetric_heat_capacity();
            }

            template <typename PhaseProperties_t>
            static value_type
            radial_heat_conductivity_calc(
                const auto &inner_radius,
                const auto &thickness,
                const PhaseProperties_t &props)
            {
                const auto temp{(1.0 + thickness / inner_radius).log()};
                Eigen::ArrayX<RealType> out{props.heat_conductivity() / temp};
                for (auto id{0ll}; id < out.size(); ++id)
                {
                    if (thickness(id) == 0.0)
                        out(id) = std::numeric_limits<RealType>::infinity();
                }

                return out;
            }
        };

        /**
         * @brief Альтернативный экструдированный кольцевой слой без наследования от VarRing.
         * @details Хранит массивы геометрии и тепловых характеристик по оси z,
         *          вычисленные из явно переданных массивов (density, specific_heat_capacity,
         *          heat_conductivity, inner_radius, thickness).
         */
        struct VarExtrudedRing
        {
            /** @brief Тип геометрического массива (1D Eigen-массив). */
            using value_type = Eigen::ArrayX<RealType>;

            /**
             * @brief Конструктор из VarRing.
             * @param casing Исходный переменный кольцевой слой.
             */
            VarExtrudedRing(const VarRing &casing)
                : VarExtrudedRing{
                      casing.density(),
                      casing.specific_heat_capacity(),
                      casing.heat_conductivity(),
                      casing.inner_radius,
                      casing.thickness}
            {
            }

            /**
             * @brief Конструктор из явных массивов физических свойств и геометрии.
             * @param density Массив плотностей по глубине [кг/м³].
             * @param specific_heat_capacity Массив удельных теплоёмкостей по глубине [Дж/(кг·К)].
             * @param heat_conductivity Массив теплопроводностей по глубине [Вт/(м·К)].
             * @param inner_radius Массив внутренних радиусов по глубине [м].
             * @param thickness Массив толщин по глубине [м].
             */
            VarExtrudedRing(
                const value_type &density,
                const value_type &specific_heat_capacity,
                const value_type &heat_conductivity,
                const value_type &inner_radius,
                const value_type &thickness)
                : thickness{thickness},
                  inner_radius{inner_radius},
                  outer_radius{inner_radius + thickness},
                  linear_heat_capacity{
                      linear_heat_capacity_calc(
                          inner_radius, thickness, density * specific_heat_capacity)},
                  radial_heat_conductivity{
                      radial_heat_conductivity_calc(
                          inner_radius, thickness, heat_conductivity)},
                  integral_vertical_heat_conductivity{
                      heat_conductivity * std::numbers::pi *
                      thickness * (thickness + 2.0 * inner_radius)}
            {
                for (auto id{0ll}; id < thickness.size(); ++id)
                    assert(std::abs(outer_radius(id) - inner_radius(id) - thickness(id)) < 1e-12);

                //        assert(thickness.size() == depth.size());
                assert(thickness.size() == inner_radius.size());
                assert(thickness.size() == outer_radius.size());
                assert(thickness.size() == density.size());
                assert(thickness.size() == specific_heat_capacity.size());
                assert(thickness.size() == heat_conductivity.size());
                assert(thickness.size() == linear_heat_capacity.size());
                assert(thickness.size() == radial_heat_conductivity.size());
                assert(thickness.size() == integral_vertical_heat_conductivity.size());
            }

            /** @brief Массив толщин слоя по глубине [м]. */
            const Eigen::ArrayX<RealType> thickness;
            /** @brief Массив внутренних радиусов по глубине [м]. */
            const Eigen::ArrayX<RealType> inner_radius;
            /** @brief Массив внешних радиусов по глубине [м]. */
            const Eigen::ArrayX<RealType> outer_radius;
            /** @brief Массив удельных теплоёмкостей по глубине [Дж/(кг·К)]. */
            const Eigen::ArrayX<RealType> specific_heat_capacity;
            /** @brief Массив коэффициентов теплопроводности по глубине [Вт/(м·К)]. */
            const Eigen::ArrayX<RealType> heat_conductivity;

            /** @brief Массив линейных теплоёмкостей слоя по глубине [Дж/(м·К)]. */
            const Eigen::ArrayX<RealType> linear_heat_capacity;
            /** @brief Массив радиальных теплопроводностей по глубине [Вт/К]: λ/ln(r_o/r_i). */
            const Eigen::ArrayX<RealType> radial_heat_conductivity;
            /** @brief Массив интегральных вертикальных теплопроводностей по глубине [Вт·м/К]. */
            const Eigen::ArrayX<RealType> integral_vertical_heat_conductivity;

            /**
             * @brief Массив площадей поперечных сечений по глубине [м²].
             * @return π × (r_o - r_i) × (r_o + r_i).
             */
            const Eigen::ArrayX<RealType> area() const
            {
                return std::numbers::pi *
                       (outer_radius - inner_radius) *
                       (outer_radius + inner_radius);
            }

        private:
            /**
             * @brief Вычисляет линейную теплоёмкость массива узлов.
             * @param inner_radius Массив внутренних радиусов.
             * @param thickness Массив толщин.
             * @param volumetric_heat_capacity Массив объёмных теплоёмкостей.
             * @return Массив линейных теплоёмкостей.
             */
            static value_type
            linear_heat_capacity_calc(
                const auto &inner_radius,
                const auto &thickness,
                const auto &volumetric_heat_capacity)
            {
                return std::numbers::pi *
                       thickness * (2 * inner_radius + thickness) *
                       volumetric_heat_capacity;
            }

            static value_type
            radial_heat_conductivity_calc(
                const auto &inner_radius,
                const auto &thickness,
                const auto &heat_conductivity)
            {
                const auto temp{(1.0 + thickness / inner_radius).log()};
                Eigen::ArrayX<RealType> out{heat_conductivity / temp};
                for (auto id{0ll}; id < out.size(); ++id)
                {
                    if (thickness(id) == 0.0)
                        out(id) = std::numeric_limits<RealType>::infinity();
                }

                return out;
            }
        };

        /**
         * @brief Полная конструкция скважины (обсадная колонна), экструдированная на z-сетку.
         * @details Агрегирует вектор из MaterialType::Size объектов ExtrudedRing (поток, труба,
         *          затрубное пространство, колонна, цемент). Предоставляет методы для
         *          вычисления тепловых характеристик всей конструкции в виде массивов по оси z.
         */
        struct ExtrudedCasing
        {
            /**
             * @brief Конструктор из вектора экструдированных кольцевых слоёв.
             * @param completion Вектор из MaterialType::Size объектов ExtrudedRing (порядок: Flow..Cement).
             */
            ExtrudedCasing(const std::vector<ExtrudedRing> &completion)
                : sandwich{completion},
                  sandface_radius{completion.back().outer_radius},
                  flow_radius{completion.front().outer_radius},
                  column_outer_radius{completion[MaterialType::Column].outer_radius}
            {
            }

            /** @brief Вектор кольцевых слоёв (Flow, Tube, Annulus, Column, Cement). */
            const std::vector<ExtrudedRing> sandwich;
            /** @brief Внешний радиус цемента по глубине [м]. */
            const Eigen::ArrayX<RealType> sandface_radius;
            /** @brief Внешний радиус обсадной колонны по глубине [м]. */
            const Eigen::ArrayX<RealType> column_outer_radius;
            /** @brief Внешний радиус зоны потока (внутренний радиус трубы) по глубине [м]. */
            const Eigen::ArrayX<RealType> flow_radius;

            /** @brief Доступ к последнему (дальнему) кольцевому слою. @return Константная ссылка. */
            const auto &back() const { return sandwich.back(); }
            /** @brief Доступ к первому (ближнему к оси) кольцевому слою. @return Константная ссылка. */
            const auto &front() const { return sandwich.front(); }

            /** @brief Доступ к слою потока (псевдоним front()). @return Константная ссылка. */
            const auto &flow() const { return front(); }

            /**
             * @brief Доступ к кольцевому слою по индексу материала.
             * @param i Индекс слоя (MaterialType::material_type).
             * @return Константная ссылка на ExtrudedRing.
             */
            const auto &operator[](auto i) const
            {
                return sandwich[i];
            }

            /**
             * @brief Площадь поперечного сечения цементного кольца по глубине [м²].
             * @return Eigen::ArrayX<RealType> с π × thickness_цем × (r_o + r_i)_цем.
             */
            const Eigen::ArrayX<RealType> cement_area() const
            {
                const auto out{std::numbers::pi *
                               (sandwich[MaterialType::Cement].thickness) *
                               (sandwich[MaterialType::Cement].outer_radius + sandwich[MaterialType::Cement].inner_radius)};
                assert(std::all_of(out.cbegin(), out.cend(), [](const auto v)
                                   { return v > 0.0; }));
                return out;
            }

            /**
             * @brief Площадь поперечного сечения обсадки (Tube..Column) по глубине [м²].
             * @return Eigen::ArrayX<RealType> с π × (r_o_колонны - r_i_трубы) × (r_o_колонны + r_i_трубы).
             */
            const Eigen::ArrayX<RealType> casing_area() const
            {
                const auto out{std::numbers::pi *
                               (sandwich[MaterialType::Column].outer_radius - sandwich[MaterialType::Tube].inner_radius) *
                               (sandwich[MaterialType::Column].outer_radius + sandwich[MaterialType::Tube].inner_radius)};
                assert(std::all_of(out.cbegin(), out.cend(), [](const auto v)
                                   { return v > 0.0; }));
                return out;
            }

            /**
             * @brief Объёмная теплоёмкость обсадки (Tube..Column) по глубине [Дж/(м³·К)].
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> casing_volumetric_heat_capacity() const
            {
                // exclude "flow" at "i = 0" from summation!
                auto C{sandwich[MaterialType::Tube].linear_heat_capacity};
                for (ptrdiff_t i{MaterialType::Tube + 1ll}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich[i];
                    C += m.linear_heat_capacity;
                }
                C /= casing_area();
                return C;
            }

            /**
             * @brief Объёмная теплоёмкость цементного кольца по глубине [Дж/(м³·К)].
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> cement_volumetric_heat_capacity() const
            {
                return sandwich[MaterialType::Cement].linear_heat_capacity / cement_area();
            }

            /**
             * @brief Интегральная радиальная теплопроводность обсадки (Tube..Column) по глубине [Вт/К].
             * @details Последовательное соединение тепловых сопротивлений.
             */
            const Eigen::ArrayX<RealType> integral_casing_radial_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                Eigen::ArrayX<RealType> L{1.0 / sandwich[MaterialType::Tube].radial_heat_conductivity};
                for (ptrdiff_t i{MaterialType::Tube + 1ll}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich[i];
                    L += 1.0 / m.radial_heat_conductivity;
                }
                assert(std::all_of(L.cbegin(), L.cend(), [](const RealType v)
                                   { return (v > 0.0) && !std::isnan(v); }));
                return 1.0 / L;
            }

            /**
             * @brief Интегральная вертикальная теплопроводность обсадки (Tube..Column) по глубине [Вт/К].
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> integral_vertical_casing_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                Eigen::ArrayX<RealType> L{sandwich[MaterialType::Tube].integral_vertical_heat_conductivity};
                for (ptrdiff_t i{MaterialType::Tube + 1ll}; i <= MaterialType::Column; ++i)
                {
                    const auto &m = sandwich[i];
                    L += m.integral_vertical_heat_conductivity;
                }
                return L / casing_area();
            }

            /**
             * @brief Интегральная вертикальная теплопроводность цементного кольца по глубине [Вт/К].
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> integral_vertical_cement_heat_conductivity() const
            {
                // exclude "flow" at "i = 0"
                // as well as "cement2" at "i = end-1"
                // from summation!
                Eigen::ArrayX<RealType> L{sandwich[MaterialType::Cement].integral_vertical_heat_conductivity};
                return L / cement_area();
            }

            /**
             * @brief Суммарная площадь поперечного сечения (обсадка + цемент) по глубине [м²].
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> area() const
            {
                const Eigen::ArrayX<RealType> out{cement_area() + casing_area()};
                assert(std::all_of(out.cbegin(), out.cend(), [](const RealType v){return v >= 0.0;}));
                return out;
            }

            /**
             * @brief Вспомогательный интеграл по трубе для вычисления радиальной позиции узла.
             * @details I_tube = r_o² × ln(r_o/r_i) - (r_o² - r_i²)/2.
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> I_tube() const
            {
                const auto &tube{sandwich[MaterialType::Tube]};
                const Eigen::ArrayX<RealType> out{ tube.outer_radius * tube.outer_radius *
                           log(tube.outer_radius / tube.inner_radius) -
                       (tube.outer_radius - tube.inner_radius) * (tube.outer_radius + tube.inner_radius) / 2.0};
                assert(std::all_of(out.cbegin(), out.cend(), [](const RealType v){return v >= 0.0;}));
                return out;
            }

            /**
             * @brief Вспомогательный интеграл по затрубному пространству для вычисления радиальной позиции узла.
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> I_annulus() const
            {
                const auto &tube{sandwich[MaterialType::Tube]};
                const auto &annulus{sandwich[MaterialType::Annulus]};
                const Eigen::ArrayX<RealType> out{ (annulus.area() / std::numbers::pi) *
                           log(tube.outer_radius / tube.inner_radius) +
                       tube.heat_conductivity() / annulus.heat_conductivity() *
                           (annulus.outer_radius * annulus.outer_radius *
                                log(annulus.outer_radius / tube.outer_radius) -
                            annulus.area() / 2.0 / std::numbers::pi)};
                assert(std::all_of(out.cbegin(), out.cend(), [](const RealType v){return v >= 0.0;}));
                return out;
            }

            /**
             * @brief Вспомогательный интеграл по обсадной колонне для вычисления радиальной позиции узла.
             * @return Eigen::ArrayX<RealType>.
             */
            const Eigen::ArrayX<RealType> I_column() const
            {
                const auto &tube{sandwich[MaterialType::Tube]};
                const auto &annulus{sandwich[MaterialType::Annulus]};
                const auto &column{sandwich[MaterialType::Column]};
                const Eigen::ArrayX<RealType> out { (
                           log(tube.outer_radius / tube.inner_radius) +
                           tube.heat_conductivity() / annulus.heat_conductivity() *
                               log(annulus.outer_radius / annulus.inner_radius)) *
                           (column.area() / std::numbers::pi) +
                       tube.heat_conductivity() / column.heat_conductivity() *
                           (column.outer_radius * column.outer_radius * log(column.outer_radius / column.inner_radius) -
                            column.area() / 2.0 / std::numbers::pi)};
                assert(std::all_of(out.cbegin(), out.cend(), [](const RealType v){return v >= 0.0;}));
                return out;
            }

            /**
             * @brief Средневзвешенная (по объёмной теплоёмкости) радиальная позиция узла обсадки.
             * @details Используется для определения эффективного радиального узла при решении
             *          теплового уравнения для обсадки.
             * @return Eigen::ArrayX<RealType> с нормированной радиальной позицией.
             */
            const Eigen::ArrayX<RealType> T_avg() const
            {
                const auto &tube{sandwich[MaterialType::Tube]};
                const auto &annulus{sandwich[MaterialType::Annulus]};
                const auto &column{sandwich[MaterialType::Column]};

                const Eigen::ArrayX<RealType> out { (tube.volumetric_heat_capacity() * I_tube() +
                        annulus.volumetric_heat_capacity() * I_annulus() +
                        column.volumetric_heat_capacity() * I_column()) /
                       (casing_area() * casing_volumetric_heat_capacity())};
                assert(std::all_of(out.cbegin(), out.cend(), [](const RealType v){return v >= 0.0;}));
                return out;
            }

            /**
             * @brief Вычисляет радиальную позицию эффективного узла обсадки по глубине [м].
             * @details Определяет радиус, соответствующий средневзвешенной радиальной позиции T_avg(),
             *          последовательно проверяя принадлежность трубе, затрубному пространству или колонне.
             * @return Eigen::ArrayX<RealType> с радиальными позициями узлов.
             */
            const Eigen::ArrayX<RealType> radial_node_position() const
            {
                const auto &tube{sandwich[MaterialType::Tube]};
                const auto &annulus{sandwich[MaterialType::Annulus]};
                const auto &column{sandwich[MaterialType::Column]};

                const auto T{T_avg()};

                Eigen::ArrayX<RealType> out(T.size());

                for (auto id{0ll}; id < T.size(); ++id)
                {
                    const auto R{tube.inner_radius(id) * std::exp(T(id))};
                    assert(R > tube.inner_radius(id));
                    if (R < tube.outer_radius(id))
                        out(id) = R;
                    else
                    {
                        const RealType R{
                            annulus.inner_radius(id) *
                            exp(
                                (T(id) - std::log(tube.outer_radius(id) / tube.inner_radius(id))) /
                                (tube.heat_conductivity()(id) / annulus.heat_conductivity()(id)))};
                        assert(R > annulus.inner_radius(id));
                        if (R < column.inner_radius(id))
                            out(id) = R;
                        else
                        {
                            const RealType R{
                                column.inner_radius(id) *
                                std::exp(
                                    (T(id) - std::log(tube.outer_radius(id) / tube.inner_radius(id)) -
                                     (tube.heat_conductivity()(id) / annulus.heat_conductivity()(id)) *
                                         std::log(annulus.outer_radius(id) / annulus.inner_radius(id))) /
                                    (tube.heat_conductivity()(id) / column.heat_conductivity()(id)))};
                            assert(R > column.inner_radius(id));
                            assert(R < column.outer_radius(id));
                            out(id) = R;
                        }
                    }
                }
                return out;
            }

            /**
             * @brief Вычисляет тепловое сопротивление ζ₀ от оси (inner_radius трубы) до радиуса r1.
             * @details Используется для задания граничного условия на границе обсадки и цемента.
             *          Учитывает послойное сопротивление: труба → затрубное пространство → колонна.
             * @param r1 Массив радиальных позиций [м].
             * @return Eigen::ArrayX<RealType> с тепловым сопротивлением [К/(Вт/м)].
             */
            const Eigen::ArrayX<RealType> zeta_0(const auto r1) const
            {
                const auto &Tube{sandwich[MaterialType::Tube]};
                const auto &Annulus{sandwich[MaterialType::Annulus]};
                const auto &Column{sandwich[MaterialType::Column]};

                Eigen::ArrayX<RealType> out(r1.size());

                for (auto id{0ll}; id < r1.size(); ++id)
                    out(id) = r1(id) < Tube.outer_radius(id)
                                  ? log(r1(id) / Tube.inner_radius(id)) / Tube.heat_conductivity()(id)
                              : (r1(id) < Column.inner_radius(id))
                                  ? 1 / Tube.radial_heat_conductivity(id) + log(r1(id) / Tube.outer_radius(id)) / Annulus.heat_conductivity()(id)
                                  : 1 / Tube.radial_heat_conductivity(id) + 1 / Annulus.radial_heat_conductivity(id) + log(r1(id) / Column.inner_radius(id)) / Column.heat_conductivity()(id);
                return out;
            }

            /**
             * @brief Вычисляет тепловое сопротивление ζ₀₂ от оси до внешнего радиуса r2 (внутри цемента).
             * @param r2 Радиальная позиция внутри цементного кольца [м] (скаляр).
             * @return Eigen::ArrayX<RealType> с тепловым сопротивлением [К/(Вт/м)].
             */
            const Eigen::ArrayX<RealType> zeta_02(const RealType r2) const
            {
                const auto &Column{sandwich[MaterialType::Column]};
                const auto &Sandface{sandwich[MaterialType::Cement]};
                return 1 / integral_casing_radial_heat_conductivity() +
                       log(r2 / Column.outer_radius) / Sandface.heat_conductivity();
            }

        private:
            /** @brief Возвращает число слоёв. @return Количество слоёв. */
            const size_t size() const
            {
                return sandwich.size();
            }
        };

        /**
         * @brief Фабрика ExtrudedCasing из Casing<VarRing>.
         * @details Проецирует все слои VarRing на равномерную z-сетку, создавая ExtrudedRing.
         */
        struct VarExtrudedCasingFactory
        {
            /**
             * @brief Создаёт ExtrudedCasing из Casing<VarRing>.
             * @param completion Модель обсадной колонны с переменными параметрами.
             * @return ExtrudedCasing с экструдированными кольцевыми слоями.
             */
            static ExtrudedCasing create(
                const Casing<VarRing> &completion)
            {
                using namespace std;

                vector<ExtrudedRing> extruded_rings;
                extruded_rings.reserve(MaterialType::Size);
                for (ptrdiff_t i{MaterialType::Front}; i <= MaterialType::Back; ++i)
                {
                    extruded_rings.push_back(ExtrudedRing{VarRing{completion[(MaterialType::material_type)i]}});
                }

                ExtrudedCasing casing{extruded_rings};
                return casing;
            }
        };

    } // Completion

} // GPN

#pragma warning(pop)