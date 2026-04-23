/**
 * @file CompressibleGasSolverFactory.hpp
 * @brief Фабрика солверов давления и вспомогательных операторов для сжимаемого газа.
 * @details Определяет:
 *          - @ref GPN::CompressibleGasSolverFactory::Capacity — ёмкостный оператор
 *            (произведение порового объёма на плотность газа);
 *          - @ref GPN::CompressibleGasSolverFactory::Laplace — диффузионный оператор
 *            (произведение проницаемости на K = ρ/μ, умноженное на площадь грани контрольного объёма);
 *          - @ref GPN::CompressibleGasSolverFactory::create_solver_ptr — фабричный метод
 *            создания солвера с передачей этих операторов.
 */
#pragma once

#include <memory>
#include <vector>

#include <Injector/Grids/Defines.h>

namespace GPN
{
    /**
     * @brief Фабрика солверов давления для сжимаемого газа.
     * @details Содержит вложенные шаблонные структуры @ref Capacity и @ref Laplace,
     *          реализующие нелинейные операторы уравнения фильтрации газа,
     *          а также статический фабричный метод @ref create_solver_ptr.
     */
    struct CompressibleGasSolverFactory
    {
    public:
        /**
         * @brief Ёмкостный оператор для уравнения фильтрации газа.
         * @details Вычисляет произведение порового объёма контрольного объёма
         *          на плотность газа: @f$ V_{pore} \cdot \rho(T, P) @f$.
         *          В непроницаемых слоях (is_permeable = 0) добавляется 1,
         *          чтобы СЛАУ оставалась невырожденной.
         *          Также предоставляет производную по давлению для
         *          линеаризации нелинейного уравнения.
         * @tparam Gas_t Тип газа (должен предоставлять density и density.D_DP).
         */
        template <typename Gas_t>
        struct Capacity
        {
            /**
             * @brief Конструктор ёмкостного оператора.
             * @param porosity Пористость по слоям (одномерный вектор).
             * @param gas Константная ссылка на объект газа.
             * @param temperature Поле температуры в области коллектора (отображение).
             * @param init_P Поле давления на начало шага интегрирования (отображение).
             * @param is_permeable Лог-индикатор проницаемых слоёв (0 — непроницаемый).
             * @param volumes Объёмы контрольных объёмов (двумерный массив).
             */
            Capacity(
                const auto &porosity,
                const Gas_t &gas,
                const cMapGridNodeValues2D &temperature,
                const cMapGridNodeValues2D &init_P,
                const auto &is_permeable,
                const auto &volumes)
                : pore_volume{volumes.array().colwise() * porosity.array()},
                  gas{gas},
                  T{temperature},
                  init_P{init_P},
                  is_permeable_log{is_permeable}
            {
                assert(pore_volume.rows() == volumes.rows());
                assert(pore_volume.cols() == volumes.cols());
                assert(is_permeable.rows() == volumes.rows());
                assert(T.rows() == volumes.rows());
                assert(T.cols() == volumes.cols());
                assert(init_P.rows() == volumes.rows());
                assert(init_P.cols() == volumes.cols());
                for (auto row{0ll}; row < pore_volume.rows(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                    {
                        for (auto col{0ll}; col < pore_volume.cols(); ++col)
                            assert(pore_volume(row, col) == 0.0);
                    }
                }
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Capacity(Capacity &&) noexcept = default;
            Capacity(const Capacity &) = delete;

            /**
             * @brief Вычисляет ёмкостный член: @f$ V_{pore} \cdot \rho(T, P) @f$.
             * @details В непроницаемых узлах возвращает 1 (заглушка для невырожденности СЛАУ).
             * @param P Текущее (пробное) поле давления в области коллектора.
             * @return Двумерный массив ёмкостных коэффициентов для каждого
             *         контрольного объёма.
             */
            const GridNodeValues2D operator()(const auto &P) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return (pore_volume * gas.density(T, P)).colwise() + (1.0 - is_permeable());
            }

            /**
             * @brief Вычисляет ёмкостный член для начального поля давления.
             * @return Двумерный массив @f$ V_{pore} \cdot \rho(T, P^0) @f$.
             */
            const GridNodeValues2D init_capacity() const
            {
                return operator()(init_P);
            }

            /**
             * @brief Вычисляет производную ёмкостного члена по давлению:
             *        @f$ V_{pore} \cdot \partial\rho/\partial P @f$.
             * @details Используется при линеаризации нелинейного уравнения
             *          фильтрации (метод Ньютона или Пикара).
             * @param P Текущее поле давления.
             * @return Двумерный массив производных ёмкостного коэффициента.
             */
            const GridNodeValues2D D_DP(const auto &P) const
            {
                assert(T.rows() == P.rows());
                assert(T.cols() == P.cols());
                return pore_volume * gas.density.D_DP(T, P);
            }

            /**
             * @brief Возвращает лог-индикатор проницаемых слоёв.
             * @return Константная ссылка на вектор индикаторов.
             */
            const auto &is_permeable() const
            {
                return is_permeable_log;
            }

        protected:
            /**
             * @brief Поровый объём каждого контрольного объёма:
             *        произведение объёма ячейки на пористость.
             */
            const GridNodeValues2D pore_volume;
            /**
             * @brief Поле температуры в области коллектора (стационарное,
             *        отображение без копирования данных).
             */
            const cMapGridNodeValues2D T;
            /**
             * @brief Поле давления на начало шага интегрирования
             *        (отображение без копирования данных).
             */
            const cMapGridNodeValues2D init_P;
            /** @brief Ссылка на лог-индикатор проницаемых слоёв. */
            const LogValuesContainer &is_permeable_log;
            /** @brief Константная ссылка на объект газа. */
            const Gas_t &gas;
        };

        /**
         * @brief Диффузионный оператор (Лапласов оператор) для уравнения фильтрации газа.
         * @details Вычисляет коэффициенты потока на гранях контрольных объёмов:
         *          @f$ kh_{ij} \cdot K(T_{ij}, P_{ij}) @f$,
         *          где @f$ K = \rho/\mu @f$, @f$ T_{ij} @f$ и @f$ P_{ij} @f$ —
         *          значения на грани (среднеарифметические из соседних узлов).
         * @tparam Gas_t Тип газа (должен предоставлять K и K.D_DP).
         */
        template <typename Gas_t>
        struct Laplace
        {
            /**
             * @brief Конструктор диффузионного оператора.
             * @param face_permeability Проницаемость на гранях контрольных объёмов,
             *        нормальных ко второй оси (умноженная на площадь грани).
             * @param gas Константная ссылка на объект газа.
             * @param temperature Поле температуры в коллекторе (отображение).
             * @param init_P Поле давления на начало шага интегрирования (отображение).
             * @param is_permeable Лог-индикатор проницаемых слоёв.
             */
            Laplace(
                const auto &face_permeability,
                const Gas_t &gas,
                const cMapGridNodeValues2D &temperature,
                const cMapGridNodeValues2D &init_P,
                const auto &is_permeable)
                : face_permeability{face_permeability},
                  gas{gas},
                  face_T{face_value(temperature)},
                  face_init_P{face_value(init_P)}
            {
                assert(is_permeable.rows() == face_permeability.rows());
                assert(face_T.rows() == face_permeability.rows());
                assert(face_T.cols() == face_permeability.cols());
                assert(face_init_P.rows() == face_permeability.rows());
                assert(face_init_P.cols() == face_permeability.cols());
                assert(is_permeable.rows() == face_permeability.rows());
                for (auto row{0ll}; row < face_permeability.rows(); ++row)
                {
                    if (is_permeable(row) == 0.0)
                    {
                        for (auto col{0ll}; col < face_permeability.cols(); ++col)
                            assert(face_permeability(row, col) == 0.0);
                    }
                }
            }

            // only move ctor is allowed to avoid copying of 2D arrays
            Laplace(Laplace &&) noexcept = default;
            Laplace(const Laplace &) = delete;

            /**
             * @brief Вычисляет коэффициенты диффузии для текущего поля давления:
             *        @f$ kh_{ij} \cdot K(T_{ij}, P_{ij}) @f$.
             * @param P Текущее поле давления в области коллектора.
             * @return Контейнер коэффициентов диффузии на гранях контрольных объёмов.
             */
            const FaceValuesContainer operator()(const auto &P) const
            {
                return init_diffusion_impl(face_value(P));
            }

            /**
             * @brief Вычисляет коэффициенты диффузии для начального поля давления.
             * @return Контейнер @f$ kh_{ij} \cdot K(T_{ij}, P^0_{ij}) @f$.
             */
            const FaceValuesContainer init_diffusion() const
            {
                return init_diffusion_impl(face_init_P);
            }

            /**
             * @brief Вычисляет производную коэффициента диффузии по давлению:
             *        @f$ kh_{ij} \cdot \partial K/\partial P @f$.
             * @details Используется при линеаризации нелинейного уравнения.
             * @param P Текущее поле давления в области коллектора.
             * @return Контейнер производных коэффициента диффузии.
             */
            const FaceValuesContainer D_DP(const auto &P) const
            {
                const FieldTD::P face_P{face_value(P)};
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return (face_permeability.array() * gas.K.D_DP(face_T, face_P)).eval();
            }

            /**
             * @brief Проницаемость на гранях контрольных объёмов (умноженная на
             *        площадь грани): @f$ kh_{ij} @f$.
             */
            const FaceValuesContainer face_permeability;
            /**
             * @brief Поле температуры на гранях контрольных объёмов (среднеарифметическое
             *        из соседних узлов), стационарное.
             */
            const FieldTD::T /*FaceValuesContainer*/ face_T;
            /**
             * @brief Поле давления на гранях контрольных объёмов на начало шага
             *        (среднеарифметическое из соседних узлов).
             */
            const FieldTD::P /*FaceValuesContainer*/ face_init_P;
            /** @brief Константная ссылка на объект газа. */
            const Gas_t &gas;

        private:
            /**
             * @brief Вычисляет среднеарифметическое значение поля на гранях
             *        контрольных объёмов, нормальных ко второй оси.
             * @param field Поле в узлах (размер nz × nr).
             * @return Значения на гранях (размер nz × (nr-1)).
             */
            static auto face_value(const auto &field)
            {
                const ptrdiff_t size{field.cols() - 1ll};
                return ((field.leftCols(size) + field.rightCols(size)) / 2.0).eval();
            }

            /**
             * @brief Вычисляет коэффициенты диффузии по заданному полю давления на гранях.
             * @param face_P Поле давления на гранях контрольных объёмов.
             * @return Произведение @f$ kh_{ij} \cdot K(T_{ij}, P_{ij}) @f$.
             */
            const auto init_diffusion_impl(const auto &face_P) const
            {
                assert(face_T.rows() == face_P.rows());
                assert(face_T.cols() == face_P.cols());
                return (face_permeability.array() * gas.K(face_T, face_P)).eval();
            }
        };

        /**
         * @brief Создаёт гидродинамический солвер для газа с нелинейными операторами.
         * @details Собирает объекты @ref Capacity и @ref Laplace из текущих полей
         *          температуры и давления коллектора, затем создаёт солвер
         *          через разделяемый указатель.
         * @tparam Well_t Тип скважины.
         * @tparam FluidField_t Тип поля флюида (предоставляет face_permeability_axes2).
         * @param well Объект скважины.
         * @param fluid_field Поле флюида — источник проницаемости на гранях.
         * @param collector_temperature Поле температуры в коллекторе (отображение).
         * @param collector_pressure Поле давления в коллекторе на начало шага (отображение).
         * @param cur_time Текущий момент времени (для инициализации солвера).
         * @return Разделяемый указатель на созданный солвер.
         */
        template <
            typename Well_t,
            typename FluidField_t>
        static auto create_solver_ptr(
            const Well_t &well,
            const FluidField_t /*GasHydrodynamic::CompressibleGasField*/ &fluid_field,
            const auto &collector_temperature,
            const cMapGridNodeValues2D &collector_pressure,
            const RealType cur_time)
        {
            using Solver_t = typename FluidField_t::Solver_t;

            const auto &grid2D_rocks{*(well.grid2D_rocks)};
            const auto &is_permeable{well.is_permeable.log_vals};

            auto solver_ptr{std::make_shared<Solver_t>(
                Capacity{
                    well.porosity.log_vals,
                    well.fluid,
                    collector_temperature,
                    collector_pressure,
                    is_permeable,
                    grid2D_rocks.volumes()},
                Laplace{
                    fluid_field.face_permeability_axes2(),
                    well.fluid,
                    collector_temperature,
                    collector_pressure,
                    is_permeable},
                well.grid2D_rocks,
                collector_pressure,
                well, cur_time)};

            return solver_ptr;
        }
    };
} // GPN
