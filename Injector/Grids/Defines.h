/**
 * @file Defines.h
 * @brief Базовые псевдонимы типов, контейнеры и вспомогательные структуры пространства имён GPN.
 *
 * Содержит:
 * - псевдонимы типов Eigen для узлов сетки, шагов, значений на гранях;
 * - вспомогательный контейнер custom_vector;
 * - структуры геометрических примитивов (Segment, Box, Steps);
 * - базовые классы функторов начальных условий.
 */

#pragma once

#include <cassert>
#include <vector>
#include <memory>

#include <Eigen/Core>

namespace GPN
{
    /**
     * @brief Вспомогательный контейнер на основе std::vector с доступом через operator().
     *
     * @details В режиме отладки удобно использовать стандартный контейнер std::vector
     * с проверками выхода за границы. Оператор operator()(ptrdiff_t) добавлен
     * для единообразия интерфейса с Eigen-контейнерами.
     * В релизном режиме предполагается замена на Eigen::ArrayX.
     *
     * @tparam T Тип элементов контейнера.
     */
    template <typename T>
    struct custom_vector : public std::vector<T>
    {
        /**
         * @brief Конструктор с заданным размером.
         * @param size Количество элементов.
         */
        custom_vector(size_t size)
            : std::vector<T>(size)
        {
        }

        /**
         * @brief Доступ к элементу по индексу (неконстантный).
         * @param idx Индекс элемента.
         * @return Ссылка на элемент.
         */
        T &operator()(ptrdiff_t idx)
        {
            return (*this)[static_cast<size_t>(idx)];
        }

        /**
         * @brief Доступ к элементу по индексу (константный).
         * @param idx Индекс элемента.
         * @return Константная ссылка на элемент.
         */
        const T &operator()(ptrdiff_t idx) const
        {
            return (*this)[static_cast<size_t>(idx)];
        }

        /**
         * @brief Возвращает размер контейнера как знаковое целое.
         * @return Количество элементов типа ptrdiff_t.
         */
        std::ptrdiff_t size() const
        {
            return static_cast<std::ptrdiff_t>(std::vector<T>::size());
        }

        /**
         * @brief Умножение всех элементов контейнера на скаляр.
         * @param a Скалярный множитель.
         * @return Новый контейнер с умноженными элементами.
         */
        custom_vector operator*(T a) const
        {
            custom_vector out(size());
            for (std::ptrdiff_t id{0}; id < size(); ++id)
                out(id) = (*this)(id)*a;

            return out;
        }

        /**
         * @brief Неявное преобразование к Eigen::ArrayX<T>.
         * @return Eigen-массив с теми же элементами.
         */
        operator Eigen::ArrayX<T>() const
        {
            Eigen::ArrayX<T> out(this->size());
            for (ptrdiff_t id{0}; id < out.size(); ++id)
                out(id) = (*this)(id);
            return out;
        }
    };

    /** @brief Вещественный тип, используемый во всех вычислениях. */
    using RealType = double;

    /** @brief Одномерный массив Eigen для хранения координат узлов сетки (столбец). */
    using MeshNodesContainer = Eigen::ArrayX<RealType>;

    /** @brief Одномерный массив Eigen для хранения координат узлов сетки (строка). */
    using MeshNodesContainerT = Eigen::Array<RealType, 1, -1>;

    /** @brief Псевдоним для хранения значений в узлах (например, каротажные данные). */
    using LogValuesContainer = MeshNodesContainer;

    /** @brief Контейнер для хранения значений логов, связанных с конкретными яцейками (слоями) геоллогического разреза. */
    using StepPropertyContainer = Eigen::ArrayX<RealType>;

    /** @brief Одномерный контейнер значений на внутренних гранях (столбец). */
    using InternalFaceValues = Eigen::ArrayX<RealType>;

    /** @brief Одномерный контейнер значений на внутренних гранях (строка). */
    using InternalFaceValuesT = Eigen::Array<RealType, 1, -1>;

    /**
     * @brief Контейнер координат узлов сопряженной сетки (грани контрольных объёмов).
     *
     * @details Сопряженная сетка содержит координаты граней контрольных объёмов (КО),
     * в отличие от базовой сетки, где хранятся координаты центров контрольных объёмов.
     */
    struct DualNodesContainer : public MeshNodesContainer
    {
        using Base = MeshNodesContainer;
        using MeshNodesContainer::MeshNodesContainer;
    };

    /** @brief Псевдоним для хранения шагов базовой сетки. */
    using MeshStepsContainer = MeshNodesContainer;

    /**
     * @brief Контейнер нормальных расстояний между гранями контрольного объёма.
     *
     * @details Каждый элемент — расстояние между левой и правой (или нижней и верхней)
     * гранями соответствующего контрольного объёма.
     */
    struct DualStepsContainer : public MeshNodesContainer
    {
        using MeshNodesContainer::MeshNodesContainer;

        /**
         * @brief Конструктор из std::vector.
         * @param data Вектор значений шагов.
         */
        DualStepsContainer(const std::vector<RealType> &data)
            : MeshNodesContainer(data.size())
        {
            for (std::ptrdiff_t i{0}; i < static_cast<ptrdiff_t>(data.size()); ++i)
                (*this)[i] = data[i];
        }
    };

    /** @brief Контейнер объёмов ячеек базовой сетки. */
    using ControlVolumesContainer = MeshNodesContainer;

    /** @brief Двумерный массив Eigen для значений объёмов ячеек сетки. */
    using CellVolumeContainer2D = Eigen::ArrayXX<RealType>;

    /** @brief Двумерный массив Eigen для координат узлов двумерной сетки. */
    using CellNodesContainer2D = CellVolumeContainer2D;

    /** @brief Двумерный массив Eigen для компонент потоков. */
    using FluxComponentContainer = Eigen::ArrayXX<RealType>;

    /**
     * @brief Двумерный массив Eigen для значений в узлах сетки (nz × nr).
     *
     * @details Основной тип для хранения распределенных величин (давление, температура и т.д.)
     * на двумерной расчётной сетке.
     */
    using GridNodeValues2D = Eigen::ArrayXX<RealType>;

    /** @brief Константный Eigen::Map для GridNodeValues2D (без копирования данных). */
    using cMapGridNodeValues2D = Eigen::Map<const GridNodeValues2D>;

    /** @brief Контейнер значений на гранях двумерной сетки. */
    using FaceValuesContainer = GridNodeValues2D;

    /**
     * @brief Умный указатель на изменяемый объект.
     * @tparam T Тип объекта.
     */
    template <typename T>
    using ptr = std::shared_ptr<T>;

    /**
     * @brief Умный указатель на константный объект.
     * @tparam T Тип объекта.
     */
    template <typename T>
    using cptr = std::shared_ptr<T>;

    /**
     * @brief Константа ускорения свободного падения.
     */
    struct Gravity
    {
        /**
         * @brief Возвращает значение ускорения свободного падения.
         * @return 9.81 м/с².
         */
        constexpr static RealType value() noexcept
        {
            return (RealType)9.81;
        }
    };

    /**
     * @brief Направления координатных осей в двумерной сетке.
     */
    enum struct Directions
    {
        x1,   ///< Первое координатное направление (r или x).
        x2,   ///< Второе координатное направление (z или y).
        size  ///< Количество направлений.
    };

    /**
     * @brief Скалярный параметр, возвращающий одно и то же значение для любого индекса или координаты.
     *
     * @details Используется как заглушка или для однородных свойств среды.
     */
    struct ScalarParameter
    {
        /**
         * @brief Возвращает значение параметра по целочисленному индексу.
         * @param Индекс (игнорируется).
         * @return Значение параметра.
         */
        RealType operator()(std::ptrdiff_t)
        {
            return value;
        }

        /**
         * @brief Возвращает значение параметра по вещественной координате.
         * @param Координата (игнорируется).
         * @return Значение параметра.
         */
        RealType operator()(RealType)
        {
            return value;
        }

        /**
         * @brief Неявное преобразование к вещественному числу.
         * @return Значение параметра.
         */
        operator RealType() const { return value; }

    protected:
        RealType value; ///< Хранимое значение параметра.
    };

    /**
     * @brief Распределенный параметр, заданный в узлах сетки (каротажный профиль) вдоль скважины.
     *
     * @details Хранит массив значений и обеспечивает доступ по индексу узла.
     */
    struct LogParameter
    {
        /**
         * @brief Конструктор из массива узловых значений.
         * @param values Массив значений в узлах сетки.
         */
        LogParameter(const MeshNodesContainer &values) noexcept
            : values{values}
        {
        }

        /**
         * @brief Возвращает значение параметра в узле с заданным индексом.
         * @param idx Индекс узла.
         * @return Значение параметра в узле.
         */
        RealType operator()(std::ptrdiff_t idx)
        {
            assert(idx < values.size());
            return values(idx);
        }

        /**
         * @brief Неявное преобразование к массиву узловых значений.
         * @return Копия внутреннего массива значений.
         */
        operator MeshNodesContainer() const { return values; }

    protected:
        MeshNodesContainer values; ///< Массив значений в узлах сетки.
    };

    /**
     * @brief Отрезок на числовой оси.
     */
    struct Segment
    {
        RealType start; ///< Начало отрезка.
        RealType end;   ///< Конец отрезка.

        /**
         * @brief Конструктор отрезка.
         * @param start Начало отрезка.
         * @param end   Конец отрезка (должен быть строго больше start).
         */
        Segment(RealType start, RealType end)
            : start{start},
              end{end}
        {
            assert(start < end);
        }
    };

    /**
     * @brief Прямоугольная область, заданная двумя отрезками по двум осям.
     */
    struct Box
    {
        Segment axes1; ///< Отрезок по первой оси.
        Segment axes2; ///< Отрезок по второй оси.

        /**
         * @brief Конструктор прямоугольной области.
         * @param axes1 Отрезок по первой оси.
         * @param axes2 Отрезок по второй оси.
         */
        Box(const Segment &axes1, const Segment &axes2)
            : axes1{axes1}, axes2{axes2}
        {
        }
    };

    /**
     * @brief Шаги сетки по осям r и z.
     */
    struct Steps
    {
        /** @brief Шаг по оси r. */
        struct Step_R
        {
            RealType step; ///< Величина шага по r.
        };

        /** @brief Шаг по оси z. */
        struct Step_Z
        {
            RealType step; ///< Величина шага по z.
        };

        /**
         * @brief Конструктор шагов сетки.
         * @param step_r Шаг по оси r.
         * @param step_z Шаг по оси z.
         */
        Steps(Step_R step_r, Step_Z step_z)
            : step_r{step_r}, step_z{step_z}
        {
        }

        Step_R step_r; ///< Шаг по оси r.
        Step_Z step_z; ///< Шаг по оси z.
    };

    /**
     * @brief Пространство имён для начальных условий.
     */
    namespace InitialConditions
    {
        /**
         * @brief Базовый класс функтора начальных условий для двумерной задачи.
         *
         * @details Принимает индексы узла (iz, ir) и значение координаты.
         */
        struct ICFunctorBase
        {
            /**
             * @brief Вычисляет начальное условие в узле (iz, ir) при заданной координате.
             * @param iz  Индекс узла по оси z.
             * @param ir  Индекс узла по оси r.
             * @param coord Значение координаты.
             * @return Значение начального условия.
             */
            virtual RealType operator()(const ptrdiff_t iz, const ptrdiff_t ir, const RealType coord) const = 0;
        };

        /**
         * @brief Базовый класс функтора начальных условий для одномерной задачи.
         *
         * @details Принимает индекс узла и значение координаты.
         */
        struct ICFunctorBase1D
        {
            /**
             * @brief Вычисляет начальное условие в узле по индексу и координате.
             * @param idx   Индекс узла.
             * @param coord Значение координаты.
             * @return Значение начального условия.
             */
            virtual RealType operator()(const ptrdiff_t idx, const RealType coord) const = 0;
        };
    } // InitialConditions
} // GPN