/**
 * @file MediumProperties.hpp
 * @brief Гидродинамические свойства пористой среды коллектора.
 * @details Специализации MediumProperties для газовых флюидов (`PointGas` и `FieldGas`):
 *          хранят проницаемость и подвижность флюида на гранях контрольных объёмов,
 *          а также вычисляют сжимаемость и коэффициент при операторе Лапласа для уравнения фильтрации.
 */
#pragma once

#include <Injector/Grids/Defines.h>

#include <Injector/Model/Phases/GasPhaseProperties.hpp>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Properties/FaceProperties.hpp>

namespace GPN
{
    namespace MediumProperties
    {
        /**
         * @brief Первичный шаблон (не специализирован).
         * @tparam Fluid_t Тип флюида.
         * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
         */
        template <typename Fluid_t, typename Grid2D_Rocks_t>
        struct MediumProperties;

        /**
         * @brief Специализация для однородного газа (PointGas) с постоянными свойствами.
         * @details Вычисляет проницаемость и массовую подвижность на гранях контрольных объёмов
         *          без зависимости от текущих полей температуры и давления.
         * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
         */
        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhasePointProperties::PointGas, Grid2D_Rocks_t>
        {
            using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;

            /**
             * @brief Конструктор для однородного газа PointGas.
             * @param log_properties Логи горной породы (проницаемость, пористость и т.д.).
             * @param point_gas Газ с постоянными (скалярными) свойствами.
             * @param grid2D_rocks Двумерная сетка горной породы.
             */
            MediumProperties(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties,
                const PhasePointProperties::PointGas &point_gas,
                const cptr<Grid2D_Rocks_t> &grid2D_rocks,
                const GPN::GridNodeValues2D & /*overall_temperature*/,
                const GPN::GridNodeValues2D & /*overall_pressure*/)
                : field_gas{field_gas},
                  log_properties{log_properties},
                  grid2D_rocks{*grid2D_rocks},
                  first_coord_size{grid2D_rocks->first_coord().mesh_size()},
                  second_coord_size{grid2D_rocks->second_coord().mesh_size()},

                  permeability{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability,
                              grid2D_rocks),
                          grid2D_rocks)},
                  mass_mobility{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability * point_gas.K(nullptr, nullptr),
                              grid2D_rocks),
                          grid2D_rocks)}
            {
                {
                    auto &perm_axes1 = this->permeability.face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                    auto &perm_axes2 = this->permeability.face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
                }
                {
                    auto &perm_axes1 = this->mass_mobility.face_vals_axes1;
                    perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                    auto &perm_axes2 = this->mass_mobility.face_vals_axes2;
                    perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
                }
            }



        protected:
            /** @brief Число ячеек по первой координате (вертикаль). */
            const ptrdiff_t first_coord_size;
            /** @brief Число ячеек по второй координате (радиус). */
            const ptrdiff_t second_coord_size;
            /** @brief Ссылка на логи горной породы. */
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties;
            /** @brief Проницаемость на гранях контрольных объёмов, умноженная на площадь граней. */
            FaceProperties::Permeability<Grid2D_Rocks_t> permeability;
            /** @brief Массовая подвижность (k*rho/mu) на гранях контрольных объёмов. */
            FaceProperties::Mobility<Grid2D_Rocks_t> mass_mobility;
            /** @brief Ссылка на газ с постоянными свойствами. */
            const PhasePointProperties::PointGas &field_gas;
            /** @brief Ссылка на двумерную сетку горной породы. */
            const Grid2D_Rocks_t &grid2D_rocks;
        };

        /**
         * @brief Специализация для газа с полевыми (пространственно переменными) свойствами.
         * @details Зависит от текущих полей температуры и давления; вычисляет коэффициент
         *          сжимаемости, пористость и лапласовый коэффициент фильтрации.
         * @tparam Grid2D_Rocks_t Тип двумерной сетки горной породы.
         */
        template <typename Grid2D_Rocks_t>
        struct MediumProperties<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
        {
            using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;

            /**
             * @brief Конструктор для газа с переменными свойствами FieldGas.
             * @param log_properties Логи горной породы.
             * @param field_gas Газ с пространственно переменными свойствами.
             * @param grid2D_rocks Двумерная сетка горной породы.
             * @param overall_temperature Поле температуры во всей области.
             * @param overall_pressure Поле давления во всей области.
             */
            MediumProperties(
                const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties,
                const PhaseFieldProperties::FieldGas &field_gas,
                const cptr<Grid2D_Rocks_t> &grid2D_rocks,
                const GPN::GridNodeValues2D &overall_temperature,
                const GPN::GridNodeValues2D &overall_pressure)
                : field_gas{field_gas},
                  log_properties{log_properties},
                  grid2D_rocks{*grid2D_rocks},
                  overall_temperature{overall_temperature},
                  overall_pressure{overall_pressure},
                  collector_temperature{grid2D_rocks->map(overall_temperature)},
                  collector_pressure{grid2D_rocks->map(overall_pressure)},
                  first_coord_size{grid2D_rocks->first_coord().mesh_size()},
                  second_coord_size{grid2D_rocks->second_coord().mesh_size()},

                  permeability{
                      // create permeability in every internal face of the grid
                      FaceProperties::FaceInterpolatedFieldFactory::create(
                          // create permeability in every cell
                          Properties::FieldFactory::create(
                              log_properties.permeability,
                              grid2D_rocks),
                          grid2D_rocks)}
            {
                auto perm_axes1 = const_cast<FaceProperties::Permeability<Grid2D_Rocks_t> &>(this->permeability).face_vals_axes1;
                perm_axes1 = perm_axes1.rowwise() * grid2D_rocks->second_coord().volumes().transpose();
                auto perm_axes2 = const_cast<FaceProperties::Permeability<Grid2D_Rocks_t> &>(this->permeability).face_vals_axes2;
                perm_axes2 = perm_axes2.colwise() * grid2D_rocks->first_coord().volumes();
            }

            /**
             * @brief Возвращает поле сжимаемости газа dρ/dP по текущим T и P.
             * @return Двумерный массив значений dρ/dP на контрольных объёмах коллектора.
             */
            const GridNodeValues2D medium_compressibility_field() const
            {
                return field_gas.density.D_DP(
                    FieldTD::T{collector_temperature},
                    FieldTD::P{collector_pressure});
            }

            /**
             * @brief Возвращает поле пористости коллектора.
             * @return Двумерный массив пористости (реплика 1D-каротажа по второй оси).
             */
            const auto porosity_field() const
            {
                return log_properties.porosity.log_vals.replicate(1ll, second_coord_size);
            }

            /**
             * @brief Возвращает поле объёмов контрольных объёмов.
             * @return Константная ссылка на двумерный массив объёмов.
             */
            const auto &volumes() const
            {
                return grid2D_rocks.volumes();
            }

            /**
             * @brief Возвращает поле проницаемости коллектора на узлах сетки.
             * @return Двумерный массив проницаемости (реплика 1D-каротажа по второй оси).
             */
            const auto permeability_field() const
            {
                return log_properties.permeability.log_vals.replicate(1ll, second_coord_size);
            }

            /**
             * @brief Возвращает проницаемость * площадь грани по первой оси.
             * @return Константная ссылка на значения на гранях контрольных объёмов.
             */
            const auto &permeability_face_area_axes1() const
            {
                return permeability.face_vals_axes1;
            }

            /**
             * @brief Возвращает проницаемость * площадь грани по второй оси.
             * @return Константная ссылка на значения на гранях контрольных объёмов.
             */
            const auto &permeability_face_area_axes2() const
            {
                return permeability.face_vals_axes2;
            }

            /**
             * @brief Возвращает лапласовый коэффициент k*K(T,P) по первой оси.
             * @details Вычисляет подвижность газа по средним T и P на гранях.
             * @return Массив значений лапласового коэффициента на внутренних гранях по оси 1.
             */
            const auto laplace_factor_axes_1() const
            {
                const FieldTD::T T{(collector_temperature.topRows(first_coord_size - 1ll) +
                                    collector_temperature.bottomRows(first_coord_size - 1ll)) /
                                   2.0};
                const FieldTD::P P{(collector_pressure.topRows(first_coord_size - 1ll) +
                                    collector_pressure.bottomRows(first_coord_size - 1ll)) /
                                   2.0};
                return FaceValuesContainer{permeability_face_area_axes1() * field_gas.K(T, P)};
            }
            /**
             * @brief Возвращает лапласовый коэффициент k*K(T,P) по второй оси.
             * @details Вычисляет подвижность газа по средним T и P на гранях.
             * @return Массив значений лапласового коэффициента на внутренних гранях по оси 2.
             */
            const auto laplace_factor_axes_2() const
            {
                const FieldTD::T T{(collector_temperature.leftCols(second_coord_size - 1ll) +
                                    collector_temperature.rightCols(second_coord_size - 1ll)) /
                                   2.0};
                const FieldTD::P P{(collector_pressure.leftCols(second_coord_size - 1ll) +
                                    collector_pressure.rightCols(second_coord_size - 1ll)) /
                                   2.0};
                return FaceValuesContainer{permeability_face_area_axes2() * field_gas.K(T, P)};
            }

        protected:
            /** @brief Число ячеек по первой координате (вертикаль). */
            const ptrdiff_t first_coord_size;
            /** @brief Число ячеек по второй координате (радиус). */
            const ptrdiff_t second_coord_size;
            /** @brief Ссылка на каротажные данные горной породы. */
            const Logs::Rocks::CoreSampleLogs<Grid1D_t> &log_properties;
            /** @brief Проницаемость на гранях контрольных объёмов. */
            const FaceProperties::Permeability<Grid2D_Rocks_t> permeability;
            /** @brief Ссылка на газ с переменными свойствами. */
            const PhaseFieldProperties::FieldGas &field_gas;
            /** @brief Ссылка на поле температуры во всей расчётной области. */
            const GridNodeValues2D &overall_temperature;
            /** @brief Ссылка на поле давления во всей расчётной области. */
            const GridNodeValues2D &overall_pressure;
            /** @brief Отображение поля температуры на поддомен коллектора (только чтение). */
            const cMapGridNodeValues2D collector_temperature;
            /** @brief Отображение поля давления на поддомен коллектора (только чтение). */
            const cMapGridNodeValues2D collector_pressure;
            /** @brief Ссылка на двумерную сетку горной породы. */
            const Grid2D_Rocks_t &grid2D_rocks;
        };
    } // MediumProperties
} // GPN