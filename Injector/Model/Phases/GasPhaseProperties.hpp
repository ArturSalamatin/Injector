/**
 * @file GasPhaseProperties.hpp
 * @brief Шаблонные структуры свойств газовой фазы: базовые (BaseGas, Gas),
 *        точечные (PhasePointProperties) и табличные полевые (PhaseFieldProperties).
 * @details Поддерживает два режима использования:
 *          - PhasePointProperties: свойства заданы скалярными константами (PointGas).
 *          - PhaseFieldProperties: свойства заданы таблицами (T, P) с билинейной
 *            интерполяцией (FieldGas).
 */
#pragma once

#include <cassert>
#include <algorithm>
#include <cmath>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/ThermodynamicParameters.hpp>

namespace GPN
{
    namespace Phases
    {
        /**
         * @brief Базовый шаблонный класс свойств газа без производных величин.
         * @details Хранит вязкость, плотность, удельную теплоёмкость и теплопроводность.
         * @tparam Viscosity_t Тип представления вязкости.
         * @tparam Density_t Тип представления плотности.
         * @tparam SpecificHeatCapacity_t Тип представления удельной теплоёмкости.
         * @tparam HeatConductivity_t Тип представления теплопроводности.
         */
        template <
            typename Viscosity_t,
            typename Density_t,
            typename SpecificHeatCapacity_t,
            typename HeatConductivity_t>
        struct BaseGas
        {
            /**
             * @brief Конструктор из таблиц (или точечных значений) физических свойств.
             * @param viscosity_table Вязкость газа.
             * @param density_table Плотность газа.
             * @param specific_heat_capacity_table Удельная теплоёмкость газа.
             * @param heat_conductivity Теплопроводность газа.
             */
            BaseGas(const Viscosity_t &viscosity_table,
                    const Density_t &density_table,
                    const SpecificHeatCapacity_t &specific_heat_capacity_table,
                    const HeatConductivity_t heat_conductivity)
                : viscosity{viscosity_table},
                  density{density_table},
                  specific_heat_capacity{specific_heat_capacity_table},
                  heat_conductivity{heat_conductivity}
            {
            }

            /** @brief Плотность газа. */
            const Density_t density;
            /** @brief Динамическая вязкость газа. */
            const Viscosity_t viscosity;
            /** @brief Удельная теплоёмкость газа. */
            const SpecificHeatCapacity_t specific_heat_capacity;
            /** @brief Коэффициент теплопроводности газа. */
            const HeatConductivity_t heat_conductivity;
        };

        /**
         * @brief Полный шаблонный класс свойств газа с производными термодинамических величин.
         * @details Расширяет BaseGas коэффициентом подвижности K = ρ/μ,
         *          объёмной теплоёмкостью, коэффициентом Джоуля–Томсона и адиабатическим множителем.
         * @tparam Viscosity_t Тип представления вязкости.
         * @tparam Density_t Тип представления плотности.
         * @tparam K_t Тип представления коэффициента подвижности.
         * @tparam VolumeticHeatCapacity_t Тип представления объёмной теплоёмкости.
         * @tparam SpecificHeatCapacity_t Тип представления удельной теплоёмкости.
         * @tparam JouleThomson_t Тип представления коэффициента Джоуля–Томсона.
         * @tparam AdiabaticFactor_t Тип представления адиабатического множителя.
         * @tparam HeatConductivity_t Тип представления теплопроводности.
         */
        template <
            typename Viscosity_t,
            typename Density_t,
            typename K_t,
            typename VolumeticHeatCapacity_t,
            typename SpecificHeatCapacity_t,
            typename JouleThomson_t,
            typename AdiabaticFactor_t,
            typename HeatConductivity_t>
        struct Gas : public BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>
        {
            /** @brief Псевдоним базового класса. */
            using Base = BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>;
            /**
             * @brief Конструктор из полного набора свойств газа.
             * @param viscosity_table Вязкость газа.
             * @param density_table Плотность газа.
             * @param specific_heat_capacity_table Удельная теплоёмкость газа.
             * @param joule_thomson Коэффициент Джоуля–Томсона.
             * @param adiabatic_factor Адиабатический множитель.
             * @param heat_conductivity Теплопроводность газа.
             */
            Gas(const Viscosity_t &viscosity_table,
                const Density_t &density_table,
                const SpecificHeatCapacity_t &specific_heat_capacity_table,
                const JouleThomson_t &joule_thomson,
                const AdiabaticFactor_t &adiabatic_factor,
                const HeatConductivity_t &heat_conductivity)
                : Base{viscosity_table, density_table, specific_heat_capacity_table, heat_conductivity},
                  K{K_t{Base::density, Base::viscosity}},
                  volumetric_heat_capacity{
                      VolumeticHeatCapacity_t{
                          Base::density,
                          Base::specific_heat_capacity}},
                  JT{joule_thomson},
                  adiabatic_factor{adiabatic_factor}
            {
            }

            /** @brief Коэффициент подвижности газа K = ρ/μ [кг/(м³·Па·с)]. */
            const K_t K;
            /** @brief Объёмная теплоёмкость газа [Дж/(м³·К)]. */
            const VolumeticHeatCapacity_t volumetric_heat_capacity;
            /** @brief Коэффициент Джоуля–Томсона [К/Па]. */
            const JouleThomson_t JT;
            /** @brief Адиабатический множитель для теплового члена уравнения энергии. */
            const AdiabaticFactor_t adiabatic_factor;
        };
    } // Phases

    /**
     * @brief Точечные (скалярные) свойства газовой фазы.
     * @details Все величины являются константами, не зависящими от T и P.
     *          Производные по T и P тождественно равны нулю.
     */
    namespace PhasePointProperties
    {
        /**
         * @brief Базовый класс точечного физического свойства газа.
         * @details Наследует PointTD::TDProperty и предоставляет единообразный
         *          интерфейс оператора вызова и производных D_DT, D_DP.
         */
        struct SomePhasePointProperty : public PointTD::TDProperty
        {
            using PointTD::TDProperty::TDProperty;

            /**
             * @brief Возвращает константное значение свойства (независимо от T и P).
             * @return Численное значение свойства.
             */
            RealType operator()(
                [[maybe_unused]] const auto & /*PointTD::T t*/,
                [[maybe_unused]] const auto & /*PointTD::P p*/) const
            {
                return SomePhasePointProperty::val;
            }

            /**
             * @brief Производная по температуре (тождественно равна нулю).
             * @return 0.0.
             */
            constexpr RealType D_DT(
                [[maybe_unused]] const auto /*PointTD::T*/,
                [[maybe_unused]] const auto /*PointTD::P*/) const
            {
                return 0.0;
            }
            /**
             * @brief Производная по давлению (тождественно равна нулю).
             * @return 0.0.
             */
            constexpr RealType D_DP(
                [[maybe_unused]] const auto /*PointTD::T*/,
                [[maybe_unused]] const auto /*PointTD::P*/) const
            {
                return 0.0;
            }
        };

        /**
         * @brief Точечная динамическая вязкость газа [Па·с].
         */
        struct Viscosity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        /**
         * @brief Точечная плотность газа [кг/м³].
         */
        struct Density : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        /**
         * @brief Точечный коэффициент подвижности газа K = ρ/μ [кг/(м³·Па·с)].
         */
        struct K : public SomePhasePointProperty
        {
            /**
             * @brief Конструктор: вычисляет K = density / viscosity.
             * @param density Плотность газа.
             * @param viscosity Вязкость газа.
             */
            K(
                const Density &density,
                const Viscosity &viscosity)
                : SomePhasePointProperty{density / viscosity}
            {
            }
        };
        /**
         * @brief Точечная удельная теплоёмкость газа [Дж/(кг·К)].
         */
        struct SpecificHeatCapacity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        /**
         * @brief Точечная объёмная теплоёмкость газа [Дж/(м³·К)].
         * @details Вычисляется как произведение density × specific_heat_capacity.
         */
        struct VolumetricHeatCapacity : public SomePhasePointProperty
        {
            /**
             * @brief Конструктор: вычисляет объёмную теплоёмкость как density × specific_heat_capacity.
             * @param density Плотность газа.
             * @param specific_heat_capacity Удельная теплоёмкость газа.
             */
            VolumetricHeatCapacity(
                const Density &density,
                const SpecificHeatCapacity &specific_heat_capacity)
                : SomePhasePointProperty{density * specific_heat_capacity}
            {
            }
        };
        /**
         * @brief Точечный коэффициент Джоуля–Томсона газа [К/Па].
         */
        struct JouleThomson : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };
        /**
         * @brief Точечный адиабатический множитель газа.
         */
        struct AdiabaticFactor : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };

        /**
         * @brief Точечная теплопроводность газа [Вт/(м·К)].
         */
        struct HeatConductivity : public SomePhasePointProperty
        {
            using SomePhasePointProperty::SomePhasePointProperty;
        };

        /**
         * @brief Псевдоним газа с точечными (константными) свойствами.
         */
        using PointGas = Phases::Gas<
            Viscosity, Density, K,
            VolumetricHeatCapacity,
            SpecificHeatCapacity,
            JouleThomson,
            AdiabaticFactor,
            HeatConductivity>;
    } // PhasePointProperties

    /**
     * @brief Полевые (табличные) свойства газовой фазы с билинейной интерполяцией по T и P.
     */
    namespace PhaseFieldProperties
    {
        /**
         * @brief Базовый класс табличного физического свойства газа.
         * @details Хранит двумерную таблицу значений на равномерной сетке (T, P)
         *          и реализует билинейную интерполяцию, а также вычисление частных
         *          производных по температуре (D_DT) и давлению (D_DP).
         */
        struct SomePhaseTableProperty
        {
            /**
             * @brief Конструктор из одномерных осей T и P и таблицы значений.
             * @param T Ось температур (равномерная сетка).
             * @param P Ось давлений (равномерная сетка).
             * @param table_values Таблица значений свойства размером nT × nP.
             */
            SomePhaseTableProperty(
                const ColumnTD::T &T, const ColumnTD::P &P,
                const auto &table_values)
                : T{T}, P{P}, table_values{table_values},
                  t_step{T(1ll) - T(0ll)},
                  p_step{P(1ll) - P(0ll)},
                  cell_area{(T(1ll) - T(0ll)) * (P(1ll) - P(0ll))}
            {
                assert(table_values.rows() == T.rows());
                assert(table_values.cols() == P.rows());

                // verify step uniformity
                assert(t_step > 0.0);
                for (auto row{1ll}; row < T.rows() - 1ll; ++row)
                    assert(std::abs(T(row + 1ll) - T(row) - t_step) < 1E-10 * t_step);

                // verify step uniformity
                assert(p_step > 0.0);
                for (auto row{1ll}; row < P.rows() - 1ll; ++row)
                    assert(std::abs(P(row + 1ll) - P(row) - p_step) < 1E-10 * p_step);
            }

            /** @brief Конструктор копирования. */
            SomePhaseTableProperty(const SomePhaseTableProperty &) = default;
            /** @brief Конструктор перемещения. */
            SomePhaseTableProperty(SomePhaseTableProperty &&) = default;

            /**
             * @brief Интерполированное значение свойства в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Интерполированное значение.
             */
            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return bilinear_interpolator(t, p);
            }

            /**
             * @brief Интерполированные значения свойства на двумерном поле (t, p).
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D с интерполированными значениями.
             */
            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                // std::cout << "T:\n" << (GridNodeValues2D)t << std::endl;
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            (*this)(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            /**
             * @brief Частная производная свойства по температуре в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Значение ∂f/∂T.
             */
            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                return T_diff(t, p);
            }
            /**
             * @brief Частная производная свойства по температуре на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂f/∂T.
             */
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            T_diff(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }
            /**
             * @brief Частная производная свойства по давлению в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Значение ∂f/∂P.
             */
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                return P_diff(t, p);
            }
            /**
             * @brief Частная производная свойства по давлению на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂f/∂P.
             */
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            P_diff(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            /**
             * @brief Неявное преобразование к GridNodeValues2D (возвращает таблицу значений).
             * @return Константная ссылка на таблицу значений.
             */
            operator const GridNodeValues2D &() const
            {
                return table_values.array();
            }

        protected:
            /** @brief Ось температур табличной сетки. */
            const MeshNodesContainer T;
            /** @brief Ось давлений табличной сетки. */
            const MeshNodesContainer P;
            /** @brief Таблица значений свойства (nT × nP). */
            const GridNodeValues2D table_values;

            /** @brief Шаг по температуре в табличной сетке. */
            const RealType t_step;
            /** @brief Шаг по давлению в табличной сетке. */
            const RealType p_step;
            /** @brief Площадь ячейки таблицы (t_step × p_step). */
            const RealType cell_area;

        private:
            /**
             * @brief Билинейный интерполятор значения свойства в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Интерполированное значение.
             */
            const RealType bilinear_interpolator(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};
                const auto t_c{std::clamp(static_cast<RealType>(t), T_l, T_r)};
                const auto p_c{std::clamp(static_cast<RealType>(p), P_l, P_r)};

                return (
                           table_values(t_r_id, p_l_id) * (P_r - p_c) * (t_c - T_l) +
                           table_values(t_l_id, p_l_id) * (P_r - p_c) * (T_r - t_c) +
                           table_values(t_r_id, p_r_id) * (p_c - P_l) * (t_c - T_l) +
                           table_values(t_l_id, p_r_id) * (p_c - P_l) * (T_r - t_c)) /
                       cell_area;
            }
            /**
             * @brief Вычисляет частную производную по температуре, дифференцируя билинейную интерполяцию таблицы.
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Значение ∂f/∂T.
             */
            const RealType T_diff(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};
                const auto p_c{std::clamp(static_cast<RealType>(p), P_l, P_r)};

                return (
                           table_values(t_r_id, p_l_id) * (P_r - p_c) -
                           table_values(t_l_id, p_l_id) * (P_r - p_c) +
                           table_values(t_r_id, p_r_id) * (p_c - P_l) -
                           table_values(t_l_id, p_r_id) * (p_c - P_l)) /
                       cell_area;
            }
            /**
             * @brief Вычисляет частную производную по давлению, дифференцируя билинейную интерполяцию таблицы.
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return Значение ∂f/∂P.
             */
            const RealType P_diff(const PointTD::T &t, const PointTD::P &p) const
            {
                const ptrdiff_t t_l_id{
                    std::min(T.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((t - T(0ll)) / t_step))))};
                const ptrdiff_t p_l_id{
                    std::min(P.rows() - 2ll,
                             std::max(0ll,
                                      static_cast<ptrdiff_t>(std::floor((p - P(0ll)) / p_step))))};
                const ptrdiff_t t_r_id{t_l_id + 1ll};
                const ptrdiff_t p_r_id{p_l_id + 1ll};
                const auto T_l{T(t_l_id)}, T_r{T(t_r_id)};
                const auto P_l{P(p_l_id)}, P_r{P(p_r_id)};
                const auto t_c{std::clamp(static_cast<RealType>(t), T_l, T_r)};

                return (
                           -table_values(t_r_id, p_l_id) * (t_c - T_l) -
                           table_values(t_l_id, p_l_id) * (T_r - t_c) +
                           table_values(t_r_id, p_r_id) * (t_c - T_l) +
                           table_values(t_l_id, p_r_id) * (T_r - t_c)) /
                       cell_area;
            }
        };

        /**
         * @brief Шаблонный класс частного двух табличных свойств газа.
         * @details Реализует f = top / bottom с аналитическими производными,
         *          дифференцируя билинейную интерполяцию таблицы.
         * @tparam Top_t Тип числителя.
         * @tparam Bottom_t Тип знаменателя.
         */
        template <
            typename Top_t,
            typename Bottom_t>
        struct SomeRatioOfPhaseTableProperty
        {
            /**
             * @brief Конструктор из числителя и знаменателя.
             * @param top Числитель (хранится по ссылке).
             * @param bottom Знаменатель (хранится по ссылке).
             */
            SomeRatioOfPhaseTableProperty(
                const Top_t &top,
                const Bottom_t &bottom)
                : top{top}, bottom{bottom}
            {
            }

            /**
             * @brief Значение частного в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return top(t,p) / bottom(t,p).
             */
            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return top(t, p) / bottom(t, p);
            }
            /**
             * @brief Частная производная частного по температуре в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return ∂(top/bottom)/∂T.
             */
            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                const auto temp{bottom(t, p)};
                return (top.D_DT(t, p) - top(t, p) * bottom.D_DT(t, p) / temp) / temp;
            }
            /**
             * @brief Частная производная частного по давлению в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return ∂(top/bottom)/∂P.
             */
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                const auto temp{bottom(t, p)};
                return (top.D_DP(t, p) - top(t, p) * bottom.D_DP(t, p) / temp) / temp;
            }

            /**
             * @brief Значения частного на двумерном поле (t, p).
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D с результатами.
             */
            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                return GridNodeValues2D{
                    top(t, p) /
                    bottom(t, p)};
            }
            /**
             * @brief Производная частного по температуре на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂(top/bottom)/∂T.
             */
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                const GridNodeValues2D temp{bottom(t, p)};
                return GridNodeValues2D{(top.D_DT(t, p) - top(t, p) * bottom.D_DT(t, p) / temp) / temp};
            }
            /**
             * @brief Производная частного по давлению на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂(top/bottom)/∂P.
             */
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                const GridNodeValues2D temp{bottom(t, p)};
                return GridNodeValues2D{(top.D_DP(t, p) - top(t, p) * bottom.D_DP(t, p) / temp) / temp};
            }

        protected:
            /** @brief Числитель частного (хранится по константной ссылке). */
            const Top_t &top;
            /** @brief Знаменатель частного (хранится по константной ссылке). */
            const Bottom_t &bottom;
        };

        /**
         * @brief Шаблонный класс произведения двух табличных свойств газа.
         * @details Реализует f = left × right с аналитическими производными
         *          по правилу дифференцирования произведения.
         * @tparam Left_t Тип левого множителя.
         * @tparam Right_t Тип правого множителя.
         */
        template <
            typename Left_t,
            typename Right_t>
        struct SomeProductOfPhaseTableProperty
        {
            /**
             * @brief Конструктор из двух множителей.
             * @param left Левый множитель (хранится по ссылке).
             * @param right Правый множитель (хранится по ссылке).
             */
            SomeProductOfPhaseTableProperty(
                const Left_t &left,
                const Right_t &right)
                : left{left}, right{right}
            {
            }

            /**
             * @brief Значения произведения на двумерном поле (t, p).
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D с результатами.
             */
            const auto operator()(const FieldTD::T &t, const FieldTD::P &p) const
            {
                assert(t.rows() == p.rows());
                assert(t.cols() == p.cols());
                GridNodeValues2D out(t.rows(), t.cols());

                for (auto col{0ll}; col < out.cols(); ++col)
                {
                    for (auto row{0ll}; row < out.rows(); ++row)
                    {
                        out(row, col) =
                            left(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col))) *
                            right(
                                PointTD::T(t(row, col)),
                                PointTD::P(p(row, col)));
                    }
                }
                return out;
            }

            /**
             * @brief Значение произведения в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return left(t,p) × right(t,p).
             */
            const RealType operator()(const PointTD::T &t, const PointTD::P &p) const
            {
                return left(t, p) * right(t, p);
            }

            /**
             * @brief Частная производная произведения по температуре в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return ∂(left×right)/∂T.
             */
            RealType D_DT(const PointTD::T &t, const PointTD::P &p) const
            {
                return left.D_DT(t, p) * right(t, p) + left(t, p) * right.D_DT(t, p);
            }
            /**
             * @brief Частная производная произведения по давлению в точке (t, p).
             * @param t Точечная температура.
             * @param p Точечное давление.
             * @return ∂(left×right)/∂P.
             */
            RealType D_DP(const PointTD::T &t, const PointTD::P &p) const
            {
                return left.D_DP(t, p) * right(t, p) + left(t, p) * right.D_DP(t, p);
            }
            /**
             * @brief Производная произведения по температуре на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂(left×right)/∂T.
             */
            const auto D_DT(const FieldTD::T &t, const FieldTD::P &p) const
            {
                return GridNodeValues2D{left.D_DT(t, p) * right(t, p) + left(t, p) * right.D_DT(t, p)};
            }
            /**
             * @brief Производная произведения по давлению на двумерном поле.
             * @param t Поле температуры.
             * @param p Поле давления.
             * @return GridNodeValues2D со значениями ∂(left×right)/∂P.
             */
            const auto D_DP(const FieldTD::T &t, const FieldTD::P &p) const
            {
                return GridNodeValues2D{left.D_DP(t, p) * right(t, p) + left(t, p) * right.D_DP(t, p)};
            }

        protected:
            /** @brief Левый множитель (хранится по константной ссылке). */
            const Left_t &left;
            /** @brief Правый множитель (хранится по константной ссылке). */
            const Right_t &right;
        };

        /**
         * @brief Табличная динамическая вязкость газа (функция T и P) [Па·с].
         */
        struct Viscosity : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            Viscosity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            Viscosity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };

        /**
         * @brief Табличная плотность газа (функция T и P) [кг/м³].
         */
        struct Density : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            Density(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            Density(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        /**
         * @brief Табличный коэффициент Джоуля–Томсона газа (функция T и P) [К/Па].
         */
        struct JouleThomson : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            JouleThomson(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            JouleThomson(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        /**
         * @brief Табличный адиабатический множитель газа (функция T и P).
         */
        struct AdiabaticFactor : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            AdiabaticFactor(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            AdiabaticFactor(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        /**
         * @brief Табличная удельная теплоёмкость газа (функция T и P) [Дж/(кг·К)].
         */
        struct SpecificHeatCapacity : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            SpecificHeatCapacity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            SpecificHeatCapacity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };
        /**
         * @brief Табличная теплопроводность газа (функция T и P) [Вт/(м·К)].
         */
        struct HeatConductivity : public SomePhaseTableProperty
        {
            /** @brief Конструктор копирования из базового табличного свойства. */
            HeatConductivity(const SomePhaseTableProperty &v)
                : SomePhaseTableProperty{v}
            {
            }
            /** @brief Конструктор перемещения из базового табличного свойства. */
            HeatConductivity(SomePhaseTableProperty &&v)
                : SomePhaseTableProperty{std::move(v)}
            {
            }
        };

        /**
         * @brief Табличный коэффициент подвижности газа K = ρ/μ (функция T и P).
         */
        struct K
            : public SomeRatioOfPhaseTableProperty<
                  Density, Viscosity>
        {
            /**
             * @brief Конструктор: вычисляет K = density / viscosity.
             * @param density Табличная плотность газа.
             * @param viscosity Табличная вязкость газа.
             */
            K(
                const Density &density,
                const Viscosity &viscosity)
                : SomeRatioOfPhaseTableProperty{density, viscosity}
            {
            }
        };
        /**
         * @brief Табличная объёмная теплоёмкость газа = ρ × Cp (функция T и P) [Дж/(м³·К)].
         */
        struct VolumetricHeatcapacity
            : public SomeProductOfPhaseTableProperty<
                  Density, SpecificHeatCapacity>
        {
            /**
             * @brief Конструктор: вычисляет объёмную теплоёмкость как density × specific_heat_capacity.
             * @param density Табличная плотность газа.
             * @param specific_heat_capacity Табличная удельная теплоёмкость газа.
             */
            VolumetricHeatcapacity(
                const Density &density,
                const SpecificHeatCapacity &specific_heat_capacity)
                : SomeProductOfPhaseTableProperty{density, specific_heat_capacity}
            {
            }
        };

        /**
         * @brief Псевдоним газа с табличными (полевыми) свойствами, зависящими от T и P.
         */
        using FieldGas = Phases::Gas<
            Viscosity, Density, K,
            VolumetricHeatcapacity,
            SpecificHeatCapacity,
            JouleThomson,
            AdiabaticFactor,
            PhasePointProperties::HeatConductivity>;

    } // PhaseFieldProperties
} // GPN