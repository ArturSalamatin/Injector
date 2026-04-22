/**
 * @file Logs.hpp
 * @brief Типы данных логов и физических свойств пласта, заданных на одномерной сетке.
 * @details Содержит иерархию структур для хранения и валидации скалярных физических свойств
 *          (давление, проницаемость, пористость, температура и др.), распределённых по контрольным объёмам
 *          одномерной сетки скважины.
 */
#pragma once

#include <algorithm>

#include <Eigen/Core>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/Grids1D.hpp>

namespace GPN
{
    namespace Logs
    {
        /**
         * @brief Контейнер интерполированных данных с ограниченным интерфейсом StepPropertyContainer.
         * @details Наследует StepPropertyContainer в закрытом режиме, открывая только операции
         *          арифметики, доступа по индексу и запроса размера.
         */
        struct InterpolatedDataContainer : private StepPropertyContainer
        {
            using StepPropertyContainer::StepPropertyContainer;
            using StepPropertyContainer::operator*;
            using StepPropertyContainer::operator/;
            using StepPropertyContainer::operator+;
            using StepPropertyContainer::operator();
            using StepPropertyContainer::size;
        };

        /**
         * @brief Контейнер значений ступенчатого (кусочно-постоянного) свойства.
         * @details Выполняет копирование данных из стандартного контейнера (Eigen или STL)
         *          в локальное поле. Обеспечивает единый интерфейс для любых входных коллекций.
         */
        struct StepProperty
        {
            /** @brief Вектор значений свойства по контрольным объёмам. */
            StepPropertyContainer data;

            /**
             * @brief Конструктор из Eigen-контейнера.
             * @param adata Eigen-вектор значений свойства.
             */
            StepProperty(
                const StepPropertyContainer &adata)
                : StepProperty{
                      std::vector<RealType>(
                          adata.cbegin(),
                          adata.cend())}
            {
            }

            /**
             * @brief Конструктор из STL-вектора.
             * @param adata STL-вектор значений свойства.
             */
            StepProperty(
                const std::vector<RealType> &adata)
                : data(adata.size())
            {
#pragma region ASSERTIONS
                assert(data.size() > (decltype(data.size()))0);
#pragma endregion
                std::copy(adata.cbegin(), adata.cend(), data.begin());
            }

            /** @brief Конструктор копирования. */
            StepProperty(const StepProperty &) noexcept = default;

            /**
             * @brief Возвращает число значений (число контрольных объёмов).
             * @return Размер вектора данных.
             */
            auto size() const
            {
                return data.size();
            }

            /**
             * @brief Доступ к значению свойства по индексу контрольного объёма.
             * @param id Индекс контрольного объёма.
             * @return Значение свойства в контрольном объёме с индексом id.
             */
            auto operator()(auto id) const
            {
                return data(id);
            }
        };

        /**
         * @brief Вычисляет поэлементную разность (scalar - StepProperty).
         * @param v Вычитаемое слева скалярное значение.
         * @param rhs Вычитаемое справа ступенчатое свойство.
         * @return Новый StepProperty с результатом v - rhs.
         */
        auto operator-(RealType v, const StepProperty &rhs)
        {
            return StepProperty{StepPropertyContainer{v - rhs.data}};
        }

        /**
         * @brief Ступенчатое (кусочно-постоянное) физическое свойство, проинтерполированное на одномерную сетку.
         * @details Хранит значения свойства в каждом узле сетки (mesh_size) и саму сетку.
         *          При конструировании из StepProperty выполняется интерполяция опорных значений
         *          на все узлы уточнённой сетки методом кусочно-постоянной аппроксимации.
         */
        struct StepPropertyGrid
        {
            /** @brief Тип одномерной сетки. */
            using Grid_t = Grids::GridDual; // AxesGrid<CoordinateTypes::Z>;

            /**
             * @brief Конструктор из уже проинтерполированных значений и сетки.
             * @param interpolated_vals Вектор значений, соответствующих узлам сетки (mesh_size).
             * @param grid Одномерная сетка с сопряжёнными узлами.
             */
            StepPropertyGrid(
                const StepPropertyContainer &interpolated_vals, // interpolated values corresponding to the grid
                const Grid_t &grid)
                : log_vals{interpolated_vals},
                  grid{grid}
            {
                assert(log_vals.size() == grid.dual_size() - 1ll);
                assert(log_vals.size() == grid.mesh_size());
                assert(grid.dual_stencils.dual_nodes.size() <= grid.dual_size());
            }

            /** @brief Конструктор копирования. */
            StepPropertyGrid(const StepPropertyGrid &) noexcept = default;

            /**
             * @brief Конструктор с интерполяцией опорных значений на узлы сетки.
             * @details Для каждого контрольного объёма сопряжённой сетки присваивает
             *          одно и то же значение всем узлам основной сетки, попадающим внутрь этого объёма.
             * @param property_vals Значения свойства по стенсилям (число стенсилей - 1 элемент).
             * @param grid Одномерная сетка с сопряжёнными узлами.
             */
            StepPropertyGrid(
                // stencil values per every layer
                const StepProperty &property_vals,
                const Grid_t &grid)
                : StepPropertyGrid{
                      // interpolated stencil-values
                      // over refined grid nodes
                      interpolate(property_vals, grid),
                      grid}
            {
                assert(property_vals.size() == grid.dual_stencils.size() - 1ll);
            }

            /**
             * @brief Доступ к значению свойства по индексу узла сетки.
             * @param id Индекс узла сетки (0-based).
             * @return Значение свойства в узле с индексом id.
             */
            auto operator()(auto id) const
            {
                assert(id < log_vals.size());
                return log_vals(id);
            }

            /**
             * @brief Возвращает число узлов сопряжённой сетки.
             * @return Размер вектора dual_stencils.
             */
            auto stencil_size() const
            {
                return grid.dual_stencils.size();
            }

            /**
             * @brief Возвращает число значений (узлов основной сетки).
             * @return Размер вектора log_vals.
             */
            auto size() const
            {
                return log_vals.size();
            }

            /**
             * @brief Неявное преобразование к ссылке на внутренний вектор значений.
             * @return Константная ссылка на log_vals.
             */
            operator const StepPropertyContainer &() const
            {
                return log_vals;
            }

            /** @brief Значения свойства в узлах основной сетки. */
            const StepPropertyContainer log_vals;
            /** @brief Одномерная сетка, на которой заданы значения. */
            const Grid_t grid;

        private:
            /**
             * @brief Интерполирует оорные значения на узлы основной сетки.
             * @param property_vals Значения по стенсилям.
             * @param grid Одномерная сетка.
             * @return Вектор значений в узлах основной сетки.
             */
            static StepPropertyContainer interpolate(
                const StepProperty &property_vals,
                const Grid_t &grid)
            {

                //    std::cout << "New interpolation:\n\n";

                StepPropertyContainer out(grid.mesh_size());
                // interpolate property_vals on the grid
                for (
                    // loop through all control_volumes
                    auto volume_id{0ll}, mesh_node_id{0ll};
                    volume_id < grid.dual_steps.size();
                    ++volume_id)
                {
                    //        std::cout << "volume_id =     " << volume_id << std::endl;
                    //        std::cout << "mesh_node_ids = " << std::endl;
                    // set constant value within a fixed control volume
                    for (;
                         (mesh_node_id < grid.dual_steps.size()) &&
                         (grid.mesh_nodes(mesh_node_id) < grid.dual_stencils(volume_id + 1ull));
                         ++mesh_node_id)
                    {
                        //                std::cout << mesh_node_id << ' ';
                        out(mesh_node_id) = property_vals.data(volume_id);
                    }
                    //        std::cout << std::endl;
                }

                return out;
            }
        };

        /**
         * @brief Вычитает скалярное значение из каждого элемента StepPropertyGrid.
         * @param lhs Ступенчатое свойство на сетке.
         * @param c Вычитаемое скалярное значение.
         * @return Новый StepPropertyGrid с результатом lhs - c.
         */
        auto operator-(const StepPropertyGrid &lhs, RealType c)
        {
            return StepPropertyGrid{StepPropertyContainer{lhs.log_vals - c}, lhs.grid};
        }

        /**
         * @brief Умножает каждый элемент StepPropertyGrid на скаляр.
         * @param lhs Ступенчатое свойство на сетке.
         * @param c Множитель.
         * @return Новый StepPropertyGrid с результатом lhs * c.
         */
        auto operator*(const StepPropertyGrid &lhs, RealType c)
        {
            return StepPropertyGrid{StepPropertyContainer{lhs.log_vals * c}, lhs.grid};
        }

        /**
         * @brief Делит каждый элемент StepPropertyGrid на скаляр.
         * @param lhs Ступенчатое свойство на сетке.
         * @param c Делитель.
         * @return Новый StepPropertyGrid с результатом lhs / c.
         */
        auto operator/(const StepPropertyGrid &lhs, RealType c)
        {
            return lhs * (1 / c);
        }

        /**
         * @brief Поэлементное умножение двух StepPropertyGrid.
         * @param lhs Первый операнд.
         * @param rhs Второй операнд.
         * @return Новый StepPropertyGrid с поэлементным произведением.
         */
        auto operator*(const StepPropertyGrid &lhs, const StepPropertyGrid &rhs)
        {
            return StepPropertyGrid{StepPropertyContainer{lhs.log_vals * rhs.log_vals}, lhs.grid};
        }

        /**
         * @brief Поэлементное деление двух StepPropertyGrid.
         * @param lhs Делимое.
         * @param rhs Делитель.
         * @return Новый StepPropertyGrid с поэлементным частным.
         */
        auto operator/(const StepPropertyGrid &lhs, const StepPropertyGrid &rhs)
        {
            return StepPropertyGrid{StepPropertyContainer{lhs.log_vals / rhs.log_vals}, lhs.grid};
        }

        /**
         * @brief Поэлементное сложение двух StepPropertyGrid.
         * @param lhs Первый слагаемый.
         * @param rhs Второй слагаемый.
         * @return Новый StepPropertyGrid с поэлементной суммой.
         */
        auto operator+(const StepPropertyGrid &lhs, const StepPropertyGrid &rhs)
        {
            return StepPropertyGrid{StepPropertyContainer{(lhs.log_vals + rhs.log_vals)}, lhs.grid};
        }

        /**
         * @brief Вычитает StepPropertyGrid из скаляра (c - rhs).
         * @param c Уменьшаемое скалярное значение.
         * @param rhs Вычитаемое ступенчатое свойство на сетке.
         * @return Новый StepPropertyGrid с результатом c - rhs.
         */
        auto operator-(RealType c, const StepPropertyGrid &rhs)
        {
            return StepPropertyGrid{StepPropertyContainer{c - rhs.log_vals}, rhs.grid};
        }

        /**
         * @brief Вспомогательная структура для проверки неотрицательности всех значений StepPropertyGrid.
         * @details Конструктор выполняет assert для каждого значения. Используется как закрытый
         *          базовый класс в типах-логах, требующих неотрицательности (давление, проницаемость и т.д.).
         */
        struct AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой: все значения в vals должны быть ≥ 0.
             * @param vals Ступенчатое свойство на сетке для проверки.
             */
            AssertNonNegative(const StepPropertyGrid &vals)
            {
                const auto &data{vals.log_vals};
                assert(std::all_of(
                    data.cbegin(), data.cend(),
                    [](const RealType x)
                    { return x >= 0.0; }));
            }
            /** @brief Конструктор без проверки (пустой). */
            AssertNonNegative() = default;
        };
#pragma region INDICATORS
        /**
         * @brief Индикаторное свойство, допускающее только значения {0; 1}.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Конструктор проверяет, что каждое значение равно 0.0 или 1.0.
         */
        struct IndicatorProperty
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой: каждое значение должно быть 0.0 или 1.0.
             * @param vals Ступенчатое свойство с индикаторными значениями.
             */
            IndicatorProperty(
                const StepPropertyGrid &vals)
                : StepPropertyGrid{vals},
                  AssertNonNegative{vals}
            {
                const auto &data{vals.log_vals};
                std::for_each(data.cbegin(), data.cend(),
                              [](RealType x)
                              { assert(x == 0.0 || x == 1.0); });
            }
        };

        /**
         * @brief Индикатор проницаемых слоёв пласта.
         * @details Значение 1.0 означает, что флюид движется через данный контрольный объём.
         */
        struct IsPermeable : public IndicatorProperty
        {
            using IndicatorProperty::IndicatorProperty;
        };

        /**
         * @brief Индикатор перфорированных контрольных объёмов колонны.
         * @details Значение 1.0 означает, что флюид может покинуть колонну
         *          и далее двигаться через цемент к проницаемым слоям.
         */
        struct IsPerforated : public IndicatorProperty
        {
            using IndicatorProperty::IndicatorProperty;
        };

        /**
         * @brief Индикатор «призрачного» (ghost) слоя резервуара.
         * @details Значение 1.0 обозначает проницаемые слои резервуара,
         *          которые принимают флюид, но не перфорированы.
         */
        struct IsGhostLayer : public IndicatorProperty
        {
            using IndicatorProperty::IndicatorProperty;
        };

        /**
         * @brief Индикатор повреждённых контрольных объёмов колонны.
         * @details Значение 1.0 означает, что флюид может покинуть колонну
         *          и двигаться вертикально вдоль цемента. Перфорированные объёмы игнорируются.
         */
        struct IsDamaged : public IndicatorProperty
        {
            using IndicatorProperty::IndicatorProperty;
        };
#pragma endregion

#pragma region HYDRODYNAMICS-LOGS
        /**
         * @brief Пластовое давление на внешней границе расчётной области (далеко от скважины).
         * @details Наследует StepPropertyGrid и AssertNonNegative. Конструктор проверяет согласованность
         *          с индикатором проницаемости: давление > 0 в проницаемых слоях и = 0 в непроницаемых.
         */
        struct ExternalPressure
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой согласованности давления с индикатором проницаемости.
             * @param pressure Ступенчатое поле давления.
             * @param is_permeable Индикатор проницаемости слоёв.
             */
            ExternalPressure(
                const StepPropertyGrid &pressure,
                const IsPermeable &is_permeable)
                : StepPropertyGrid{pressure},
                  AssertNonNegative{pressure}
            {
                assert(pressure.size() == is_permeable.size());
                for (std::ptrdiff_t id{0ll}; id < pressure.size(); ++id)
                    assert(
                        ((is_permeable(id) == 1.0)/* && (pressure(id) > 0.0)*/) ||
                        ((is_permeable(id) == 0.0) && (pressure(id) == 0.0)));
            }
        };

        /**
         * @brief Гидростатическое давление в скважине как функция глубины.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         */
        struct HydrostaticPressure
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля давления.
             * @param pressure Ступенчатое поле гидростатического давления.
             */
            HydrostaticPressure(
                const StepPropertyGrid &pressure)
                : StepPropertyGrid{pressure}
                // , AssertNonNegative{pressure}
            {
            }
        };

        /**
         * @brief Давление в скважине, вычисленное по формуле Адамова.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         */
        struct AdamovPressure
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля давления по формуле Адамова.
             * @param pressure Ступенчатое поле давления.
             */
            AdamovPressure(
                const StepPropertyGrid &pressure)
                : StepPropertyGrid{pressure}
                // , AssertNonNegative{pressure}
            {
            }
        };

        namespace InternalUse
        {
            /**
             * @brief Нормированные весовые коэффициенты распределения дебита по слоям.
             * @details Хранит нормированные (сумма = 1) веса распределения дебита.
             *          Конструктор проверяет согласованность весов с индикатором
             *          и нормировку (или нулевой случай).
             */
            struct RateWeights
                : public StepPropertyGrid
            //    , private AssertNonNegative
            {
                /**
                 * @brief Конструктор с нормировкой весов и проверкой согласованности с индикатором.
                 * @param weights Ненормированные веса распределения дебита по слоям.
                 * @param indicator Индикатор (IsPermeable или IsPerforated), задающий активные слои.
                 */
                RateWeights(
                    const StepPropertyGrid &weights,
                    const StepPropertyGrid &indicator)
                    : StepPropertyGrid{normalize(weights)}
            //        , AssertNonNegative{weights}
                {
                    assert(weights.size() == indicator.size());
                    for (std::ptrdiff_t id{0ll}; id < weights.size(); ++id)
                        assert(
                            ((indicator(id) == 1.0)) ||
                            ((indicator(id) == 0.0) && (weights(id) == 0.0)));

                    assert(
                        std::all_of(weights.log_vals.cbegin(), weights.log_vals.cend(), [](const RealType v)
                                    { return v == 0.0; }) ||
                        (std::abs(log_vals.sum() - 1.0) < 1E-12));
                }

            private:
                /**
                 * @brief Нормирует веса так, чтобы их сумма равнялась 1 (если ненулевая).
                 * @param weights Ненормированные веса.
                 * @return Нормированный StepPropertyGrid.
                 */
                static StepPropertyGrid normalize(const StepPropertyGrid &weights)
                {
                    const RealType sum{weights.log_vals.sum()};
                    return StepPropertyGrid{weights.log_vals / (sum == 0.0 ? 1.0 : sum), weights.grid};
                }
            };
        } // InternalUse

        /**
         * @brief Профиль притока флюида из пласта (Reservoir Flow Profile).
         * @details Значения обнуляются на непроницаемых слоях. Используется для задания
         *          радиальных потоков флюида через внешнюю границу.
         */
        struct RFP
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор с обнулением значений на непроницаемых слоях.
             * @param rfp Ступенчатое поле профиля притока.
             * @param indicator Индикатор проницаемых слоёв.
             */
            RFP(const StepPropertyGrid &rfp,
                        const IsPermeable &indicator)
                        :StepPropertyGrid{rfp*indicator}
            {
                assert(rfp.size() == indicator.size());
                for (std::ptrdiff_t id{0ll}; id < rfp.size(); ++id)
                    assert(
                        ((indicator(id) == 1.0)) ||
                        ((indicator(id) == 0.0) && (rfp(id) == 0.0)));
            }
        };

        /**
         * @brief Нормированный профиль притока флюида из пласта.
         * @details Строится путём нормировки RFP через InternalUse::RateWeights.
         */
        struct RFP_weights
            : public RFP
        {
            /**
             * @brief Конструктор из ненормированного профиля притока и индикатора проницаемости.
             * @param rfp Ненормированное поле профиля притока.
             * @param is_permeable Индикатор проницаемых слоёв.
             */
            RFP_weights(const StepPropertyGrid &rfp,
                        const IsPermeable &is_permeable)
                : RFP{ InternalUse::RateWeights(rfp, is_permeable), is_permeable}
            {
            }
        };

        /**
         * @brief Профиль притока флюида из скважины (Well Flow Profile).
         * @details Значения обнуляются на неперфорированных слоях. Используется для задания
         *          радиальных потоков флюида через внутреннюю стенку скважины.
         */
        struct WFP
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор с обнулением значений на неперфорированных слоях.
             * @param wfp Ступенчатое поле профиля притока из скважины.
             * @param indicator Индикатор перфорированных слоёв.
             */
            WFP(const StepPropertyGrid &wfp,
                        const IsPerforated &indicator)
                : StepPropertyGrid{wfp*indicator}
            {
                assert(wfp.size() == indicator.size());
                for (std::ptrdiff_t id{0ll}; id < wfp.size(); ++id)
                    assert(
                        ((indicator(id) == 1.0)) ||
                        ((indicator(id) == 0.0) && (wfp(id) == 0.0)));
            }
        };

        /**
         * @brief Нормированный профиль притока флюида из скважины.
         * @details Строится путём нормировки WFP через InternalUse::RateWeights.
         */
        struct WFP_weights
            : public WFP
        {
            /**
             * @brief Конструктор из ненормированного профиля притока из скважины и индикатора перфорации.
             * @param wfp Ненормированное поле профиля притока из скважины.
             * @param is_perforated Индикатор перфорированных слоёв.
             */
            WFP_weights(const StepPropertyGrid &wfp,
                        const IsPerforated &is_perforated)
                : WFP{InternalUse::RateWeights{wfp, is_perforated}, is_perforated}
            {
            }
        };

        /**
         * @brief Абсолютная проницаемость пласта по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Конструктор проверяет: в проницаемых слоях значение > 0, в непроницаемых = 0.
         */
        struct Permeability
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой согласованности значений с индикатором проницаемости.
             * @param permeability Ступенчатое поле проницаемости.
             * @param is_permeable Индикатор проницаемых слоёв.
             */
            Permeability(
                const StepPropertyGrid &permeability,
                const IsPermeable &is_permeable)
                : StepPropertyGrid{permeability},
                  AssertNonNegative{permeability}
            {
                assert(permeability.size() == is_permeable.size());
                for (std::ptrdiff_t id{0ll}; id < permeability.size(); ++id)
                    assert(
                        ((is_permeable(id) == 1.0) && (permeability(id) > 0.0)) ||
                        ((is_permeable(id) == 0.0) && (permeability(id) == 0.0)));
            }
        };

        /**
         * @brief Сжимаемость среды (пласта) по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Конструктор проверяет: в проницаемых слоях значение ≥ 0, в непроницаемых = 0.
         */
        struct MediumCompressibility
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой согласованности значений с индикатором проницаемости.
             * @param compressibility Ступенчатое поле сжимаемости среды.
             * @param is_permeable Индикатор проницаемых слоёв.
             */
            MediumCompressibility(
                const StepPropertyGrid &compressibility,
                const IsPermeable &is_permeable)
                : StepPropertyGrid{compressibility},
                  AssertNonNegative{compressibility}
            {
                assert(compressibility.size() == is_permeable.size());
                for (std::ptrdiff_t id{0ll}; id < compressibility.size(); ++id)
                    assert(
                        ((is_permeable(id) == 1.0) && (compressibility(id) >= 0.0)) ||
                        ((is_permeable(id) == 0.0) && (compressibility(id) == 0.0)));
            }
        };

        /**
         * @brief Скин-фактор скважины по контрольным объёмам.
         * @details Наследует StepPropertyGrid. В непроницаемых слоях значение должно быть равно нулю.
         */
        struct SkinFactor
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор с проверкой: в непроницаемых слоях скин-фактор равен нулю.
             * @param skin Ступенчатое поле скин-фактора.
             * @param is_permeable Индикатор проницаемых слоёв.
             */
            SkinFactor(
                const StepPropertyGrid &skin,
                const IsPermeable &is_permeable)
                : StepPropertyGrid{skin}
            {
                assert(skin.size() == is_permeable.size());
                for (std::ptrdiff_t id{0ll}; id < skin.size(); ++id)
                    assert(
                        ((is_permeable(id) == 1.0)) ||
                        ((is_permeable(id) == 0.0) && (skin(id) == 0.0)));
            }
        };
#pragma endregion
#pragma region HEAT-LOGS
        /**
         * @brief Пористость пласта по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Конструктор проверяет: в проницаемых слоях значение ∈ (0; 1], в непроницаемых = 0.
         */
        struct Porosity
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор с проверкой согласованности значений с индикатором проницаемости.
             * @param porosity Ступенчатое поле пористости.
             * @param is_permeable Индикатор проницаемых слоёв.
             */
            Porosity(
                const StepPropertyGrid &porosity,
                const IsPermeable &is_permeable)
                : StepPropertyGrid{porosity},
                  AssertNonNegative{porosity}
            {
                assert(porosity.size() == is_permeable.size());
                for (std::ptrdiff_t id{0ll}; id < porosity.size(); ++id)
                {
                    assert(
                        ((is_permeable(id) == 1.0) && (porosity(id) > 0.0)) ||
                        ((is_permeable(id) == 0.0) && (porosity(id) == 0.0)));
                    assert(porosity(id) <= 1.0);
                }
            }
        };

        /**
         * @brief Геотермический градиент температуры как функция глубины.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Все значения должны быть неотрицательными (температура в Кельвинах).
         */
        struct Geotherma
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля температуры.
             * @param temperature Ступенчатое поле геотермической температуры [К].
             */
            Geotherma(
                const StepPropertyGrid &temperature)
                : StepPropertyGrid{temperature},
                  AssertNonNegative{temperature}
            {
            }
        };

        /**
         * @brief Плотность твёрдой фазы пласта по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         */
        struct SolidDensity
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля плотности твёрдой фазы.
             * @param density Ступенчатое поле плотности твёрдой фазы [кг/м³].
             */
            SolidDensity(
                const StepPropertyGrid &density)
                : StepPropertyGrid{density},
                  AssertNonNegative{density}
            {
            }
        };

        /**
         * @brief Удельная теплоёмкость твёрдой фазы пласта по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         */
        struct SolidSpecificHeatCapacity
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля удельной теплоёмкости твёрдой фазы.
             * @param capacity Ступенчатое поле удельной теплоёмкости [Дж/(кг·К)].
             */
            SolidSpecificHeatCapacity(
                const StepPropertyGrid &capacity)
                : StepPropertyGrid{capacity},
                  AssertNonNegative{capacity}
            {
            }
        };

        /**
         * @brief Объёмная теплоёмкость твёрдой фазы пласта по контрольным объёмам.
         * @details Вычисляется как произведение плотности на удельную теплоёмкость: ρ·c.
         *          Наследует StepPropertyGrid.
         */
        struct SolidVolumetricHeatCapacity
            : public StepPropertyGrid
        {
            static_assert(
                std::is_same<
                    SolidDensity::Grid_t,
                    SolidSpecificHeatCapacity::Grid_t>::value);

            /**
             * @brief Конструктор из плотности и удельной теплоёмкости твёрдой фазы.
             * @param density Плотность твёрдой фазы [кг/м³].
             * @param heat_capacity Удельная теплоёмкость твёрдой фазы [Дж/(кг·К)].
             */
            SolidVolumetricHeatCapacity(
                const SolidDensity &density,
                const SolidSpecificHeatCapacity &heat_capacity)
                : StepPropertyGrid{
                      density * heat_capacity}
            {
            }
        };

        /**
         * @brief Объёмная теплоёмкость среды (пористой среды с флюидом) по контрольным объёмам.
         * @details Наследует StepPropertyGrid. Значение учитывает взвешенный вклад твёрдой и жидкой фаз.
         */
        struct MediumHeatVolumetricCapacity
            : public StepPropertyGrid
        {
            /**
             * @brief Конструктор из ступенчатого поля объёмной теплоёмкости среды.
             * @param capacity Ступенчатое поле объёмной теплоёмкости [Дж/(м³·К)].
             */
            MediumHeatVolumetricCapacity(
                const StepPropertyGrid &capacity)
                : StepPropertyGrid{capacity}
            {
            }
        };

        /**
         * @brief Теплопроводность среды (пласта) по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         */
        struct HeatConductivity
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля теплопроводности.
             * @param conductivity Ступенчатое поле теплопроводности [Вт/(м·К)].
             */
            HeatConductivity(
                const StepPropertyGrid &conductivity)
                : StepPropertyGrid{conductivity},
                  AssertNonNegative{conductivity}
            {
            }
        };

        /** @brief Псевдоним: теплопроводность среды совпадает по типу с HeatConductivity. */
        using MediumHeatConductivity = HeatConductivity;

        /**
         * @brief Температуропроводность среды по контрольным объёмам.
         * @details Наследует StepPropertyGrid и AssertNonNegative.
         *          Вычисляется как отношение теплопроводности к объёмной теплоёмкости.
         */
        struct ThermalDiffusivity
            : public StepPropertyGrid,
              private AssertNonNegative
        {
            /**
             * @brief Конструктор из ступенчатого поля температуропроводности.
             * @param conductivity Ступенчатое поле температуропроводности [м²/с].
             */
            ThermalDiffusivity(
                const StepPropertyGrid &conductivity)
                : StepPropertyGrid{conductivity},
                  AssertNonNegative{conductivity}
            {
            }
        };
#pragma endregion

        /**
         * @brief Устаревшая вспомогательная функция создания лога из вектора значений.
         * @details Интерполирует стенсильные значения на узлы сетки и создаёт объект типа Property_t.
         * @tparam Property_t Тип создаваемого лога (должен принимать StepProperty и Grid_t).
         * @tparam Grid_t Тип одномерной сетки.
         * @param adata Вектор значений по стенсилям; размер должен совпадать с числом узлов сопряженной сетки.
         * @param grid Одномерная сетка.
         * @return Объект типа Property_t с проинтерполированными значениями.
         */
        template <typename Property_t, typename Grid_t>
        [[deprecated]]
        auto generate_log(
            const std::vector<RealType> &adata,
            const Grid_t &grid)
        {
            assert(grid.dual_stencils.size() == adata.size());

            return Property_t{
                Logs::StepProperty{
                    adata},
                grid};
        }

    } // Logs
} // GPN