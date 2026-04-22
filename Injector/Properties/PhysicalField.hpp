/**
 * @file PhysicalField.hpp
 * @brief Двумерное поле физического свойства на узлах сетки и фабрика таких полей.
 * @details Содержит шаблонный класс Field<Grid2D_t>, представляющий скалярное физическое поле
 *          на узлах двумерной сетки, а также фабрику FieldFactory для его построения
 *          из одномерных каротажных данных. Определяет псевдонимы для свойств горных пород,
 *          гидродинамических и тепловых характеристик.
 */
#pragma once

#include <memory>
#include <type_traits>
#include <omp.h>
#include <cassert>

#include <Eigen/Core>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Properties/Logs.hpp>

namespace GPN
{
    namespace Properties
    {
        /**
         * @brief Скалярное физическое поле на узлах двумерной сетки.
         * @details Хранит матрицу значений свойства размером nz×nr, соответствующую узлам
         *          двумерной сетки. Первая ось (Axes1) обязана совпадать с CoordinateTypes::Z.
         *          Используется как базовый тип для всех физических полей в пространстве имён Properties.
         * @tparam Grid2D_t Тип двумерной сетки; должен удовлетворять Grid2D_t::Dim() == 2
         *         и иметь Axes1 == CoordinateTypes::Z.
         */
        template <typename Grid2D_t>
        struct Field
        {
            /** @brief Псевдоним типа сетки. */
            using Grid_type = Grid2D_t;

            static_assert(Grid_type::Dim() == 2ull);
            static_assert(
                std::is_same<
                    typename Grid_type::Axes1,
                    CoordinateTypes::Z>::value);

            /** @brief Конструктор копирования (по умолчанию). */
            Field(const Field &) noexcept = default;
            /** @brief Конструктор перемещения (по умолчанию). */
            Field(Field &&) noexcept = default;

            /**
             * @brief Конструктор из матрицы значений и указателя на сетку.
             * @param vals Матрица значений свойства в узлах сетки (nz×nr).
             * @param grid Указатель на двумерную сетку (константный разделяемый).
             */
            Field(const GridNodeValues2D &vals,
                  const cptr<Grid_type> grid)
                : its_values{vals},
                  grid{grid}
            {
                assert(its_values.rows() == grid->first_coord().mesh_size());
                assert(its_values.cols() == grid->second_coord().mesh_size());
                assert(grid->second_coord().mesh_size() > 0ll);
            }

            /**
             * @brief Возвращает константную ссылку на матрицу значений свойства.
             * @return Константная ссылка на GridNodeValues2D.
             */
            const auto &values() const { return its_values; }

            /**
             * @brief Возвращает изменяемую ссылку на матрицу значений свойства.
             * @return Ссылка на GridNodeValues2D.
             */
            auto &values() { return its_values; }

            /**
             * @brief Возвращает значение свойства в узле (first, second).
             * @param first Индекс вдоль первой оси (Z).
             * @param second Индекс вдоль второй оси (R).
             * @return Значение свойства типа RealType.
             */
            RealType value(auto first, auto second) const { return values()(first, second); }

            /**
             * @brief Возвращает изменяемый столбец матрицы значений по индексу второй оси.
             * @param i Индекс столбца (вдоль оси R).
             * @return Выражение-столбец Eigen.
             */
            auto col(auto i)
            {
                return its_values.col(i);
            }

            /**
             * @brief Возвращает константный столбец матрицы значений по индексу второй оси.
             * @param i Индекс столбца (вдоль оси R).
             * @return Константное выражение-столбец Eigen.
             */
            const auto col(auto i) const
            {
                return its_values.col(i);
            }
            // auto row(auto i)
            // {
            //     return its_values.row(i);
            // }

            /**
             * @brief Возвращает константную строку матрицы значений по индексу первой оси.
             * @param i Индекс строки (вдоль оси Z).
             * @return Константное выражение-строка Eigen.
             */
            const auto row(auto i) const
            {
                return its_values.row(i);
            }

            /**
             * @brief Возвращает количество строк матрицы значений (число контрольных объёмов вдоль Z).
             * @return Число строк.
             */
            auto rows() const
            {
                return its_values.rows();
            }

            /**
             * @brief Возвращает количество столбцов матрицы значений (число контрольных объёмов вдоль R).
             * @return Число столбцов.
             */
            auto cols() const
            {
                return its_values.cols();
            }

            /** @brief Указатель на двумерную сетку, которой принадлежит поле. */
            const cptr<Grid_type> grid;

        protected:
            /** @brief Матрица значений свойства в узлах сетки (nz×nr). */
            GridNodeValues2D its_values;
        };

        /**
         * @brief Поэлементное деление двух полей на одной сетке.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @param lhs Делимое поле.
         * @param rhs Делитель поле.
         * @return Новое поле, содержащее результат поэлементного деления.
         */
        template <typename Grid2D_t>
        auto operator/(const Field<Grid2D_t> &lhs, const Field<Grid2D_t> &rhs)
        {
            return Field{lhs.values() / rhs.values(), lhs.grid};
        }

        /**
         * @brief Поэлементное вычитание двух полей на одной сетке.
         * @tparam Grid2D_t Тип двумерной сетки.
         * @param lhs Уменьшаемое поле.
         * @param rhs Вычитаемое поле.
         * @return Новое поле, содержащее результат поэлементного вычитания.
         */
        template <typename Grid2D_t>
        auto operator-(const Field<Grid2D_t> &lhs, const Field<Grid2D_t> &rhs)
        {
            return Field{lhs.values() - rhs.values(), lhs.grid};
        }

        /**
         * @brief Фабрика для построения двумерных полей Field из одномерных каротажных данных.
         * @details Поддерживает построение поля из одномерного вектора значений (StepPropertyContainer)
         *          или из структуры каротажа (Logs::StepPropertyGrid) с экстраполяцией вдоль второй оси.
         *          Опционально применяет набор скважинных каротажей по столбцам.
         */
        struct FieldFactory
        {
            /**
             * @brief Создаёт двумерное поле из одномерного свойства вдоль первой оси (Z).
             * @details Значение свойства экстраполируется постоянным вдоль второй оси (R).
             *          После построения выполняется проверка корректности интерполяции.
             * @tparam Grid_t Тип двумерной сетки.
             * @param property Одномерные данные свойства вдоль оси Z (StepPropertyContainer или Logs::StepPropertyGrid).
             * @param grid Указатель на двумерную сетку.
             * @return Двумерное поле Field<Grid_t>.
             */
            template <typename Grid_t>
            static Field<Grid_t> create(
                // property is along the FIRST Axes1 == Z
                const auto &property,
                const cptr<Grid_t> grid)
            {
                Field<Grid_t> field{interpolate_r(property, grid), grid};
                // check that interpolation was correct
                for (std::ptrdiff_t col{1ll}; col < field.values().cols(); ++col)
                    for (std::ptrdiff_t row{0ll}; row < field.values().rows(); ++row)
                        assert(field.value(row, 0) == field.value(row, col));

                return field;
            }

            /**
             * @brief Применяет набор скважинных каротажей к существующему полю по столбцам.
             * @details Каждый элемент вектора logs записывается в соответствующий столбец поля.
             * @tparam Container_t Тип одномерного контейнера каротажа.
             * @tparam Grid_t Тип двумерной сетки.
             * @param field Изменяемое двумерное поле.
             * @param logs Вектор одномерных каротажей по скважинам (индекс = индекс столбца сетки).
             */
            template <typename Container_t, typename Grid_t>
            static void apply(
                Field<Grid_t> &field,
                const std::vector<Container_t> &logs)
            {
                for (auto i{0ll}; i < logs.size(); ++i)
                    field.col(i) = logs[i];
                return field;
            }

            /**
             * @brief Создаёт двумерное поле из базового каротажа и набора скважинных каротажей.
             * @details Сначала строит поле из base_log, затем перезаписывает столбцы по вектору logs.
             * @tparam Container_t Тип одномерного контейнера каротажа.
             * @tparam Grid_t Тип двумерной сетки.
             * @param base_log Базовый одномерный каротаж вдоль оси Z.
             * @param logs Вектор одномерных каротажей по скважинам.
             * @param grid Указатель на двумерную сетку.
             * @return Двумерное поле Field<Grid_t>.
             */
            template <typename Container_t, typename Grid_t>
            static Field<Grid_t> create(
                const Container_t &base_log, const std::vector<Container_t> &logs,
                const cptr<Grid_t> grid)
            {
                Field temp{create(base_log, grid)};
                apply(temp, logs);
                return temp;
            }

        protected:
            /**
             * @brief Экстраполирует одномерный вектор значений постоянным вдоль второй оси сетки.
             * @tparam Grid_t Тип двумерной сетки.
             * @param log_vals Одномерный вектор значений свойства по оси Z (StepPropertyContainer).
             * @param grid Указатель на двумерную сетку.
             * @return Матрица GridNodeValues2D размером nz×nr.
             */
            template <typename Grid_t>
            static auto interpolate_r(
                const StepPropertyContainer &log_vals,
                const cptr<Grid_t> grid)
            {
                assert(log_vals.size() == grid->first_coord().mesh_size());
                assert(grid->second_coord().mesh_size() > 0ll);

                GridNodeValues2D out(grid->first_coord().mesh_size(), grid->second_coord().mesh_size());
                out.colwise() = log_vals;
                return out;
            }

            // extrapolate as const value in the Axes2 direction,
            // though, may be avoided. Element access interface through
            // operator()(i, j) is expected.
            /**
             * @brief Экстраполирует значения из структуры каротажа постоянным вдоль второй оси сетки.
             * @tparam Grid_t Тип двумерной сетки.
             * @param property Структура одномерного каротажа Logs::StepPropertyGrid.
             * @param grid Указатель на двумерную сетку.
             * @return Матрица GridNodeValues2D размером nz×nr.
             */
            template <typename Grid_t>
            static auto interpolate_r(
                const Logs::StepPropertyGrid &property,
                const cptr<Grid_t> grid)
            {
                return interpolate_r(
                    property.log_vals,
                    grid);
            }

        };

#pragma region ROCKS-PROPERTIES
        /** @brief Псевдоним поля пористости горных пород на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using Porosity = Field<Grid2D_t>;

        /** @brief Псевдоним поля проницаемости горных пород на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using Permeability = Field<Grid2D_t>;

        /** @brief Псевдоним поля подвижности флюида на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using Mobility = Field<Grid2D_t>;
#pragma endregion
#pragma region HYDRODYNAMIC-PROPERTIES
        /** @brief Псевдоним поля давления на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using Pressure = Field<Grid2D_t>;

        /** @brief Псевдоним поля сжимаемости среды на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using MediumCompressibility = Field<Grid2D_t>;
#pragma endregion
#pragma region HEAT-PROPERTIES
        /** @brief Псевдоним поля объёмной теплоёмкости среды на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using MediumHeatVolumetricCapacity = Field<Grid2D_t>;

        /** @brief Псевдоним поля объёмной теплоёмкости твёрдой фазы на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using SolidHeatVolumetricCapacity = Field<Grid2D_t>;

        /** @brief Псевдоним поля объёмной теплоёмкости флюида на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using FluidHeatVolumetricCapacity = Field<Grid2D_t>;

        /** @brief Псевдоним поля теплопроводности на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using HeatConductivity = Field<Grid2D_t>;

        /** @brief Псевдоним поля теплопроводности твёрдой фазы на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using SolidHeatConductivity = Field<Grid2D_t>;

        /** @brief Псевдоним поля теплопроводности флюида на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using FluidHeatConductivity = Field<Grid2D_t>;

        /** @brief Псевдоним поля теплопроводности среды (совпадает с HeatConductivity). */
        template <typename Grid2D_t>
        using MediumHeatConductivity = HeatConductivity<Grid2D_t>;

        /**
         * @brief Поле температуропроводности среды, вычисляемое как отношение теплопроводности к объёмной теплоёмкости.
         * @details Наследует Field<Grid2D_t>; значения инициализируются поэлементным делением
         *          conductivity / capacity при построении.
         * @tparam Grid2D_t Тип двумерной сетки.
         */
        template <typename Grid2D_t>
        struct ThermalDiffusivity
            : public Field<Grid2D_t>
        {
            /**
             * @brief Конструктор из полей теплоёмкости и теплопроводности среды.
             * @param capacity Поле объёмной теплоёмкости среды.
             * @param conductivity Поле теплопроводности среды.
             */
            ThermalDiffusivity(const Properties::MediumHeatVolumetricCapacity<Grid2D_t> &capacity,
                               const Properties::HeatConductivity<Grid2D_t> &conductivity)
                : Field<Grid2D_t>{
                      conductivity / capacity}
            {
            }
        };

        /** @brief Псевдоним пространственной компоненты эффекта Джоуля–Томсона на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using JT_SpatialComponent = Field<Grid2D_t>;

        /** @brief Псевдоним временно́й компоненты эффекта Джоуля–Томсона на узлах двумерной сетки. */
        template <typename Grid2D_t>
        using JT_TemporalComponent = Field<Grid2D_t>;
#pragma endregion
    } // Properties
} // GPN
