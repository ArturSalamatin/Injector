/**
 * @file BoundaryConditions.hpp
 * @brief Обобщённые граничные условия для 2D задач метода контрольных объёмов.
 * @details Содержит классы для описания граничных условий I, II и III рода
 *          на всех четырёх сторонах расчётной области (West, East, South, North).
 */

#pragma once

#include <memory>
#include <vector>
#include <array>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>

namespace GPN
{
    namespace BoundaryConditions
    {
        /**
         * @brief Обобщённое граничное условие для 2D расчётной сетки.
         * @details Хранит тип граничного условия на каждой из четырёх сторон области,
         *          координаты сопряжённых граней и функтор, вычисляющий значение условия.
         */
        struct GeneralBC
        {
            /**
             * @brief Вспомогательная структура, содержащая перечисления сторон и типов граничных условий.
             */
            struct BoundaryCondition
            {
                /**
                 * @brief Стороны расчётной области.
                 */
                enum Side
                {
                    East,  /**< Восточная граница (внешний контур по второй координате). */
                    West,  /**< Западная граница (скважина, внутренний контур). */
                    North, /**< Северная граница (забой скважины). */
                    South  /**< Южная граница (устье скважины). */
                };

                /**
                 * @brief Типы граничных условий.
                 */
                enum BCType
                {
                    undef,  /**< Тип не задан. */
                    first,  /**< Граничное условие I рода (Дирихле): задаётся значение неизвестного. */
                    second, /**< Граничное условие II рода (Неймана): задаётся поток. */
                    third   /**< Граничное условие III рода (Робена): задаётся линейная комбинация значения и потока. */
                };
            };

            /**
             * @brief Базовый класс функтора граничного условия.
             * @details Предоставляет описатель BC_descriptor и виртуальные операторы вызова
             *          для вычисления граничного условия в заданной точке и момент времени.
             */
            struct BCFunctorBase
            {
                /**
                 * @brief Описатель обобщённого граничного условия.
                 * @details Хранит пару (value, factor), интерпретируемую в зависимости от типа условия:
                 *          - I:   factor*T = value; factor = 1, задаётся значение.
                 *          - II:  flux = factor*T + value; factor = 0; задаётся поток.
                 *          - III: flux = factor*(T - value); задаются и factor, и value.
                 */
                struct BC_descriptor
                {
                    /**
                     * @brief Создаёт описатель граничного условия I рода.
                     * @param value Предписанное значение неизвестного на границе.
                     * @return BC_descriptor с factor = 1.
                     */
                    static BC_descriptor BC_I(const RealType value)
                    {
                        return BC_descriptor{value, 1.0};
                    }
                    /**
                     * @brief Создаёт описатель граничного условия II рода (нулевой поток или заданный поток).
                     * @param value Предписанное значение потока через грань.
                     * @return BC_descriptor с factor = 0.
                     */
                    static BC_descriptor BC_II(const RealType value)
                    {
                        return BC_descriptor{value, 0.0};
                    }
                    /**
                     * @brief Создаёт описатель граничного условия II рода с ньютоновским теплообменом.
                     * @param value Опорное значение (температура среды или поток).
                     * @param factor Коэффициент теплоотдачи.
                     * @return BC_descriptor с заданными value и factor.
                     */
                    static BC_descriptor BC_II_Newton(const RealType value, const RealType factor)
                    {
                        return BC_descriptor{value, factor};
                    }
                    /**
                     * @brief Создаёт описатель граничного условия III рода.
                     * @param value Опорное значение (температура окружающей среды).
                     * @param factor Коэффициент теплоотдачи.
                     * @return BC_descriptor с заданными value и factor.
                     */
                    static BC_descriptor BC_III(const RealType value, const RealType factor)
                    {
                        // value*factor multiplication takes place on reading
                        return BC_descriptor{value, factor};
                    }

                    /** @brief Предписанное значение (поток или значение неизвестного). */
                    const RealType value;
                    /** @brief Коэффициент при неизвестном (1 для I рода, 0 для II рода, коэффициент теплоотдачи для III рода). */
                    const RealType factor;
                    protected:
                    /**
                     * @brief Защищённый конструктор описателя.
                     * @param value Значение правой части.
                     * @param factor Коэффициент при неизвестном.
                     */
                    BC_descriptor(const RealType value, const RealType factor):
                        value{value}, factor{factor}
                    {}
                };

                /** @brief Псевдоним типа граничного условия из внешней структуры. */
                using BCType = BoundaryConditions::GeneralBC::BoundaryCondition::BCType;

                /**
                 * @brief Вычисляет описатель граничного условия при фиксированном индексе по первой координате.
                 * @param x Индекс узла по первой координате (целочисленный).
                 * @param y Координатное значение по второй (сопряжённой) оси.
                 * @param t Текущий момент времени.
                 * @param bc_type Тип граничного условия.
                 * @return BC_descriptor с вычисленными value и factor.
                 */
                virtual BC_descriptor operator()(
                    const ptrdiff_t x, RealType y, const RealType t,
                    const BoundaryCondition::BCType bc_type = BoundaryCondition::BCType::second) const = 0;

                /**
                 * @brief Вычисляет описатель граничного условия при фиксированном индексе по второй координате.
                 * @param x Координатное значение по первой (сопряжённой) оси.
                 * @param y Индекс узла по второй координате (целочисленный).
                 * @param t Текущий момент времени.
                 * @param bc_type Тип граничного условия.
                 * @return BC_descriptor с вычисленными value и factor.
                 */
                virtual BC_descriptor operator()(
                    RealType x, const ptrdiff_t y, const RealType t,
                    const BoundaryCondition::BCType bc_type = BoundaryCondition::BCType::second) const = 0;

                /**
                 * @brief Обновляет внутреннее состояние функтора (например, расходы или давления) на новом временном шаге.
                 * @param cur_time Текущий момент времени.
                 * @param step Размер временного шага.
                 */
                virtual void update_state(const RealType /*cur_time*/, const RealType /*step*/) const
                {

                }
            };

            /**
             * @brief Конструктор с единым типом граничного условия на всех четырёх сторонах.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @param grid Указатель на расчётную сетку.
             * @param functor Функтор, вычисляющий граничное условие.
             * @param bc_type Тип граничного условия, применяемый ко всем сторонам.
             */
            template <typename Grid2D_t>
            GeneralBC(
                const cptr<Grid2D_t> &grid,
                const cptr<const BCFunctorBase> functor,
                BoundaryCondition::BCType bc_type = BoundaryCondition::undef)
                : GeneralBC(
                      grid, functor,
                      std::array<BoundaryCondition::BCType, 4ull>{bc_type, bc_type, bc_type, bc_type})
            {
            }

            /**
             * @brief Конструктор с индивидуальным типом граничного условия для каждой стороны.
             * @tparam Grid2D_t Тип двумерной расчётной сетки.
             * @param grid Указатель на расчётную сетку.
             * @param functor Функтор, вычисляющий граничное условие.
             * @param bc_types Массив из четырёх типов граничных условий (South, North, West, East).
             */
            template <typename Grid2D_t>
            GeneralBC(
                const cptr<Grid2D_t> &grid,
                const ptr<const BCFunctorBase> functor,
                std::array<BoundaryCondition::BCType, 4ull> bc_types)
                : bc_types{bc_types},
                  fixed_coords{
                      grid->first_coord().dual_front(),
                      grid->first_coord().dual_back(),
                      grid->second_coord().dual_front(),
                      grid->second_coord().dual_back()},
                  functor{functor},
                  t{0.0},
                  east_bc_type(grid->first_coord().mesh_size(), bc_types[east_id])
            {
            }

            /** @brief Конструктор копирования. */
            GeneralBC(const GeneralBC &) = default;

            /**
             * @brief Обновляет текущий момент времени для последующего вычисления граничных условий.
             * @param t Новый момент времени.
             */
            void set_bc_type(const RealType t)
            {
                this->t = t;
            }

            /**
             * @brief Применяет граничное условие на западной грани к уравнению в контрольном объёме.
             * @tparam MatrixView_t Тип представления уравнения (EquationView).
             * @param view Представление строки матрицы и правой части для данного узла.
             * @param i Индекс узла по первой (вертикальной) координате.
             */
            template <typename MatrixView_t>
            void set_west_val(MatrixView_t &view, const auto i) const
            {
                const RealType y{fixed_coords[west_id]};
                const BoundaryCondition::BCType
                    bc_type{bc_types[west_id]};
                if (bc_type == BoundaryCondition::BCType::first)
                {
                    view.set_type_I((*functor)(i, y, t, bc_type));
                    return;
                }
                else if (bc_type == BoundaryCondition::BCType::second)
                {
                    view.add_rhs_type_II((*functor)(i, y, t, bc_type));
                    return;
                }
                else if (bc_type == BoundaryCondition::BCType::third)
                {
                    view.set_type_III((*functor)(i, y, t, bc_type));
                    return;
                }

                assert(false && "West boundary condition is not properly set");
            }

            /**
             * @brief Применяет граничное условие на восточной грани к уравнению в контрольном объёме.
             * @tparam MatrixView_t Тип представления уравнения (EquationView).
             * @param view Представление строки матрицы и правой части для данного узла.
             * @param i Индекс узла по первой (вертикальной) координате.
             */
            template <typename MatrixView_t>
            void set_east_val(MatrixView_t &view, const auto i) const
            {
                const RealType y{fixed_coords[east_id]};
                const BoundaryCondition::BCType
                    bc_type{ east_bc_type[i]
                        //bc_types[east_id]
                        };
                if (bc_type == BoundaryCondition::BCType::first)
                {
                    view.set_type_I((*functor)(i, y, t, bc_type));
                    return;
                }
                else if (bc_type == BoundaryCondition::BCType::second)
                {
                    view.add_rhs_type_II((*functor)(i, y, t, bc_type));
                    return;
                }

                assert(false && "East boundary condition is not properly set");
            }

            /**
             * @brief Применяет граничное условие на южной грани к уравнению в контрольном объёме.
             * @tparam MatrixView_t Тип представления уравнения (EquationView).
             * @param view Представление строки матрицы и правой части для данного узла.
             * @param i Индекс узла по второй (горизонтальной) координате.
             */
            template <typename MatrixView_t>
            void set_south_val(MatrixView_t &view, const auto i) const
            {
                const RealType x{fixed_coords[south_id]};
                const BoundaryCondition::BCType
                    bc_type{bc_types[south_id]};
                if (bc_type == BoundaryCondition::BCType::first)
                {
                    view.set_type_I((*functor)(x, i, t, bc_type));
                    return;
                }
                else if (bc_type == BoundaryCondition::BCType::second)
                {
                    view.add_rhs_type_II((*functor)(x, i, t, bc_type));
                    return;
                }

                assert(false && "South boundary condition is not properly set");
            }

            /**
             * @brief Применяет граничное условие на северной грани к уравнению в контрольном объёме.
             * @tparam MatrixView_t Тип представления уравнения (EquationView).
             * @param view Представление строки матрицы и правой части для данного узла.
             * @param i Индекс узла по второй (горизонтальной) координате.
             */
            template <typename MatrixView_t>
            void set_north_val(MatrixView_t &view, const auto i) const
            {
                const RealType x{fixed_coords[north_id]};
                const BoundaryCondition::BCType
                    bc_type{bc_types[north_id]};
                if (bc_type == BoundaryCondition::BCType::first)
                {
                    view.set_type_I((*functor)(x, i, t, bc_type));
                    return;
                }
                else if (bc_type == BoundaryCondition::BCType::second)
                {
                    view.add_rhs_type_II((*functor)(x, i, t, bc_type));
                    return;
                }

                assert(false && "North boundary condition is not properly set");
            }

        protected:
            /** @brief Текущий момент времени, используемый при вычислении граничных условий. */
            RealType t;
            /** @brief Массив типов граничных условий на четырёх сторонах расчётной области. */
            std::array<BoundaryCondition::BCType, 4ull> bc_types;
            /** @brief Вектор типов граничных условий для каждого узла восточной границы (может отличаться поузловой). */
            std::vector<BoundaryCondition::BCType> east_bc_type;
            /** @brief Фиксированные координаты сопряжённых граней (South, North, West, East). */
            const std::array<RealType, 4ull> fixed_coords;
            /** @brief Функтор, вычисляющий описатель граничного условия по координатам и времени. */
            const ptr<const BCFunctorBase> functor;

            /** @brief Индексы сторон в массиве bc_types и fixed_coords. */
            static const size_t west_id{2ull}, east_id{3ull}, south_id{0ull}, north_id{1ull};
        };
    } // BoundaryConditions
} // GPN
