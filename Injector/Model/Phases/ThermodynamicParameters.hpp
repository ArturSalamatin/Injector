/**
 * @file ThermodynamicParameters.hpp
 * @brief Типы-обёртки термодинамических параметров (температура T и давление P)
 *        для точечного, колоночного (столбец сетки), полевого и константного представлений.
 * @details Определяет четыре пространства имён: PointTD (скаляр), ColumnTD (1D-массив),
 *          FieldTD (2D-поле), ConstTD (пространственно-однородная константа).
 *          Каждое пространство содержит базовый класс TDProperty и производные T, P.
 */
#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    /**
     * @brief Точечные термодинамические параметры — скалярные значения T и P в одной точке.
     */
    namespace PointTD
    {
        /**
         * @brief Базовый тег-обёртка скалярного термодинамического параметра.
         * @details Хранит одно скалярное значение RealType. Поддерживает присваивание
         *          через const_cast для обновления физически константного поля.
         */
        struct TDProperty
        {
            /**
             * @brief Конструктор из скалярного значения.
             * @param val Численное значение термодинамического параметра.
             */
            TDProperty(const RealType val)
                : val{val}
            {
            }

            /**
             * @brief Неявное преобразование к RealType.
             * @return Численное значение параметра.
             */
            operator const RealType() const
            {
                return val;
            }

            // Overloaded assignment operator
            /**
             * @brief Оператор присваивания для обновления значения.
             * @param b Новое значение.
             * @return Ссылка на текущий объект.
             */
            TDProperty &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }

            /** @brief Численное значение термодинамического параметра. */
            const RealType val;
        };

        /**
         * @brief Точечная температура [К].
         */
        struct T : public TDProperty
        {
            // Overloaded assignment operator
            /**
             * @brief Оператор присваивания для обновления температуры.
             * @param b Новое значение температуры [К].
             * @return Ссылка на текущий объект.
             */
            T &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }
        };
        /**
         * @brief Точечное давление [Па].
         */
        struct P : public TDProperty
        {
            // Overloaded assignment operator
            /**
             * @brief Оператор присваивания для обновления давления.
             * @param b Новое значение давления [Па].
             * @return Ссылка на текущий объект.
             */
            P &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }
        };

    } // PointTD

    /**
     * @brief Одномерные (колоночные) термодинамические параметры — T и P как 1D-массивы по глубине скважины.
     */
    namespace ColumnTD
    {
        /**
         * @brief Базовый тег-обёртка одномерного термодинамического параметра.
         * @details Хранит MeshNodesContainer (1D Eigen-массив). Поддерживает
         *          поэлементный доступ и фабричный метод set_const для создания
         *          однородного поля.
         */
        struct TDProperty
        {
            //    template<typename Container2D_t>
            /**
             * @brief Конструктор из произвольного контейнера (шаблонный).
             * @param val Контейнер со значениями параметра.
             */
            TDProperty(const auto &val)
                : val{val}
            {
            }
            /**
             * @brief Конструктор из MeshNodesContainer (копирование).
             * @param val Одномерный массив значений параметра.
             */
            TDProperty(const MeshNodesContainer &val)
                : val{val}
            {
            }

            /**
             * @brief Конструктор из MeshNodesContainer (перемещение).
             * @param val Одномерный массив значений параметра.
             */
            TDProperty(MeshNodesContainer &&val)
                : val{std::move(val)}
            {
            }

            /** @brief Конструктор копирования. */
            TDProperty(const TDProperty &) = default;
            /** @brief Конструктор перемещения. */
            TDProperty(TDProperty &&) = default;

            /**
             * @brief Создаёт объект с однородным значением параметра.
             * @param val Константное значение.
             * @param rows Число узлов.
             * @return Объект TDProperty с заполненным массивом.
             */
            static TDProperty set_const(
                const RealType val, const ptrdiff_t rows)
            {
                MeshNodesContainer out(rows);
                out.fill(val);
                return TDProperty(std::move(out));
            }

            /**
             * @brief Неявное преобразование к константной ссылке на MeshNodesContainer.
             * @return Константная ссылка на внутренний массив.
             */
            operator const MeshNodesContainer &() const
            {
                return val;
            }

            /**
             * @brief Доступ к значению параметра в узле.
             * @param row Индекс узла.
             * @return Значение параметра в узле.
             */
            RealType operator()(auto row) const
            {
                return val(row);
            }

            /**
             * @brief Доступ к внутреннему массиву.
             * @return Константная ссылка на массив MeshNodesContainer.
             */
            const auto &operator()() const
            {
                return val;
            }

            /**
             * @brief Число узлов в массиве.
             * @return Количество строк массива.
             */
            const auto rows() const
            {
                return val.rows();
            }
            /**
             * @brief Число столбцов (всегда 1 для 1D-контейнера).
             * @return 1.
             */
            constexpr auto cols() const
            {
                return 1ll;
            }

        protected:
            /** @brief Внутренний одномерный массив значений. */
            const MeshNodesContainer val;
        };

        /**
         * @brief Одномерное поле температуры по глубине скважины [К].
         */
        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        /**
         * @brief Одномерное поле давления по глубине скважины [Па].
         */
        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    } // ColumnTD

    /**
     * @brief Двумерные полевые термодинамические параметры — T и P как 2D-матрицы (nz × nr).
     */
    namespace FieldTD
    {
        /**
         * @brief Базовый тег-обёртка двумерного термодинамического параметра.
         * @details Хранит GridNodeValues2D (Eigen::ArrayXXd). Поддерживает
         *          поэлементный доступ и фабричный метод set_const для создания
         *          однородного двумерного поля.
         */
        struct TDProperty
        {
            /**
             * @brief Конструктор из произвольного двумерного контейнера (шаблонный).
             * @param val Контейнер со значениями параметра.
             */
            TDProperty(const auto &val)
                : val{val}
            {
            }
            /**
             * @brief Конструктор из GridNodeValues2D (копирование).
             * @param val Двумерный массив значений параметра.
             */
            TDProperty(const GridNodeValues2D &val)
                : val{val}
            {
            }

            /**
             * @brief Конструктор из GridNodeValues2D (перемещение).
             * @param val Двумерный массив значений параметра.
             */
            TDProperty(GridNodeValues2D &&val)
                : val{std::move(val)}
            {
            }

            /** @brief Конструктор копирования. */
            TDProperty(const TDProperty &) = default;
            /** @brief Конструктор перемещения. */
            TDProperty(TDProperty &&) = default;

            /**
             * @brief Создаёт объект с однородным значением на двумерной сетке.
             * @param val Константное значение.
             * @param row Число строк сетки (nz).
             * @param col Число столбцов сетки (nr).
             * @return Объект TDProperty с заполненным двумерным массивом.
             */
            static TDProperty set_const(
                const RealType val, const ptrdiff_t row, const ptrdiff_t col)
            {
                GridNodeValues2D out(row, col);
                out.fill(val);
                return TDProperty(std::move(out));
            }

            /**
             * @brief Неявное преобразование к константной ссылке на GridNodeValues2D.
             * @return Константная ссылка на внутреннее двумерное поле.
             */
            operator const GridNodeValues2D &() const
            {
                return val;
            }

            /**
             * @brief Доступ к значению параметра в узле двумерной сетки.
             * @param row Индекс строки (ось z).
             * @param col Индекс столбца (ось r).
             * @return Значение параметра в узле (row, col).
             */
            RealType operator()(auto row, auto col) const
            {
                return val(row, col);
            }

            /**
             * @brief Число строк двумерного поля.
             * @return Количество строк.
             */
            const auto rows() const
            {
                return val.rows();
            }
            /**
             * @brief Число столбцов двумерного поля.
             * @return Количество столбцов.
             */
            const auto cols() const
            {
                return val.cols();
            }

        protected:
            /** @brief Внутреннее двумерное поле значений. */
            const GridNodeValues2D val;
        };

        /**
         * @brief Двумерное поле температуры (nz × nr) [К].
         */
        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        /**
         * @brief Двумерное поле давления (nz × nr) [Па].
         */
        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    } // FieldTD

    /**
     * @brief Пространственно-однородные (константные) термодинамические параметры.
     * @details Хранят одно скалярное значение, возвращаемое при любом запросе (row, col).
     *          Используются как упрощённое представление однородного поля.
     */
    namespace ConstTD
    {
        /**
         * @brief Базовый тег-обёртка константного термодинамического параметра.
         * @details Значение не зависит от координат: operator()(any, any) всегда возвращает val.
         */
        struct TDProperty
        {
            /**
             * @brief Конструктор из константного значения.
             * @param val Значение параметра.
             */
            TDProperty(const RealType val)
                : val{val}
            {
            }

            /**
             * @brief Неявное преобразование к RealType.
             * @return Численное значение параметра.
             */
            operator RealType() const
            {
                return val;
            }

            /**
             * @brief Возвращает константное значение независимо от координат.
             * @return Значение val.
             */
            const RealType operator()(auto, auto) const
            {
                return val;
            }

        protected:
            /** @brief Численное константное значение параметра. */
            const RealType val;
        };

        /**
         * @brief Константная температура [К].
         */
        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        /**
         * @brief Константное давление [Па].
         */
        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    }
} // GPN