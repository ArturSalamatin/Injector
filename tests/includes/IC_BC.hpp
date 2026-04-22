/**
 * @file IC_BC.hpp
 * @brief Функторы начальных и граничных условий для тепловых тестов.
 * @details Содержит FunctorIC (начальное условие по геотерме) и
 *          FunctorBC (граничные условия: ось симметрии, внешний контур,
 *          устье и забой скважины).
 */

#pragma once

#include <Injector/Grids/Defines.h>
#include <Injector/History/History.hpp>

#include <Injector/Solver/InitialCondition.hpp>
#include <Injector/Solver/State2D.hpp>

#include <Injector/Properties/Logs.hpp>

using VR = std::vector<GPN::RealType>;

namespace GPN
{
  /**
   * @brief Функтор начального условия: температура задаётся геотермой.
   * @details Начальная температура в каждом узле (z_id, r_id) равна значению
   *          геотермы в соответствующем слое z_id.
   */
  struct FunctorIC : public GPN::InitialConditions::ICFunctorBase
  {
    /**
     * @brief Конструктор.
     * @param geotherma Ссылка на объект геотермы (распределение пластовой температуры).
     */
    FunctorIC(const Logs::Geotherma &geotherma)
        : geotherma{geotherma}
    {
    }

    /**
     * @brief Возвращает начальную температуру в узле (z_id, r_id) в момент t.
     * @param z_id Индекс слоя по вертикали.
     * @return Температура геотермы в слое z_id.
     */
    RealType operator()(const ptrdiff_t z_id, const ptrdiff_t, GPN::RealType) const override
    {
      return geotherma(z_id);
    }

  protected:
    /** @brief Ссылка на объект геотермы. */
    const Logs::Geotherma &geotherma;
  };

  /**
   * @brief Фабрика начального состояния температуры на основе геотермы.
   * @tparam Grid_t_ptr Тип указателя на двумерную сетку.
   * @param t0       Начальный момент времени.
   * @param grid     Указатель на двумерную сетку.
   * @param geotherma Объект геотермы для инициализации температуры.
   * @return State2D, заполненный начальными значениями температуры по геотерме.
   */
  template <typename Grid_t_ptr>
  auto ICFactory(const RealType t0, const Grid_t_ptr grid, const Logs::Geotherma &geotherma)
  {
    return EqSolver::State::State2D{EqSolver::State::State2D::FillWithFunctor(*grid, FunctorIC{geotherma}, t0)};
  }

  /**
   * @brief Функтор граничных условий для уравнения теплопередачи.
   * @details Реализует граничные условия на всех четырёх границах:
   *          - West (r = r_min): условие второго рода, нулевой поток (ось симметрии);
   *          - East (r = r_max): условие первого рода (геотерма) или второго рода (нулевой поток);
   *          - South (z = z_min): условие второго рода, конвективный поток с температурой притока;
   *          - North (z = z_max): условие второго рода, конвективный поток с температурой геотермы забоя.
   * @tparam History_t      Тип объекта истории работы скважины.
   * @tparam Hydro_t        Тип гидродинамической модели (не используется напрямую).
   * @tparam RatesFactory_t Тип фабрики расходов (поставляет тепловые потоки на гранях).
   */
  template <typename History_t, typename Hydro_t, typename RatesFactory_t>
  struct FunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
  {
    using Grid2D_t = Grids::StructuredCylinderGrid2DAxisymmetric;
    using BCType = BoundaryConditions::GeneralBC::BoundaryCondition::BCType;

    /**
     * @brief Конструктор.
     * @param history    Указатель на объект истории (температура притока).
     * @param flow_field Указатель на фабрику расходов (объёмный тепловой поток на гранях).
     * @param geotherma  Ссылка на объект геотермы.
     * @param grid_ptr   Указатель на двумерную сетку.
     */
    FunctorBC(
                const cptr<History_t> history,
        const cptr<RatesFactory_t> flow_field,
        const Logs::Geotherma &geotherma,
        const cptr<const Grid2D_t> grid_ptr)
        : flow_field{flow_field},
          geotherma{geotherma},
          history{history},
          grid_ptr{grid_ptr}
    {
    }

    /**
     * @brief Граничное условие на West/East границах (по оси r).
     * @details West (r = r_min, ось симметрии): нулевой диффузионный поток (BC_II = 0).
     *          East (r = r_max, внешний контур): BC_I с геотермой (для добывающей скважины)
     *          или BC_II = 0 (для нагнетательной скважины).
     * @param z_id    Индекс слоя по вертикали.
     * @param r       Радиальная координата сопряжённого узла грани.
     * @param t       Текущее время.
     * @param bc_type Тип граничного условия (первого или второго рода).
     * @return Дескриптор граничного условия.
     */
    BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType t,
                        const BCType bc_type) const override
    {
      if (r == grid_ptr->second_coord().dual_front())
      {
        assert(bc_type == BCType::second);
        return BC_descriptor::BC_II(0.0); // bc at the axis of symmetry, r == 0.0
      }

      if (r == grid_ptr->second_coord().dual_back())
      {                // bc at the external contour
        if (bc_type == // geotherma is set for producer
            BCType::first)
          return BC_descriptor::BC_I(geotherma(z_id));
        //  return geotherma(z_id);
        else if (bc_type == // zero diffusion flux for injector
                 BCType::second)
          return BC_descriptor::BC_II(0.0);
        //  return 0.0;
      }

      assert(false);
      return BC_descriptor::BC_I(0.0);
    //  return 0.0;
    }

    /**
     * @brief Граничное условие на South/North границах (по оси z).
     * @details South (z = z_min, устье): конвективный поток при притоке с температурой истории.
     *          North (z = z_max, забой): конвективный поток при притоке с температурой геотермы забоя.
     * @param z    Вертикальная координата сопряжённого узла грани.
     * @param r_id Индекс узла по радиальной оси.
     * @param t    Текущее время.
     * @return Дескриптор граничного условия второго рода (конвективный поток).
     */
    BC_descriptor operator()(const RealType z, const ptrdiff_t r_id, const RealType t,
                        const BCType) const override
    {
      if (z == grid_ptr->first_coord().dual_front())
      { // inflow with temperature from history,
        // outflow is accounted for in the matrix
        return BC_descriptor::BC_II(std::max(0.0, flow_field->get_heat_flow_in_axes1()(0ll, r_id)) * history->temperature());
      //  return std::max(0.0, flow_field->get_heat_flow_in_axes1()(0ll, r_id)) * history->temperature();
      }

      if (z == grid_ptr->first_coord().dual_back())
      {
        // outflow -- duffusion flux is zero, min -> 0.0
        // inflow -- geotherm inflows from the bottom hole
        return BC_descriptor::BC_II(std::min(0.0, flow_field->get_heat_flow_in_axes1()(
                                 grid_ptr->first_coord().dual_size() - 1ll, r_id)) *
               geotherma.log_vals.tail(1ll)(0ll));
        // return std::min(0.0, flow_field->get_heat_flow_in_axes1()(
        //                          grid_ptr->first_coord().dual_size() - 1ll, r_id)) *
        //        geotherma.log_vals.tail(1ll)(0ll);
      }

      assert(false);
      return BC_descriptor::BC_I(0.0);
    //  return 0.0;
    }

  protected:
    /** @brief Ссылка на объект геотермы. */
    const Logs::Geotherma &geotherma;
    /** @brief Указатель на двумерную сетку. */
    const cptr<const Grid2D_t> grid_ptr;
    /** @brief Указатель на фабрику расходов (объёмный тепловой поток на гранях). */
    const cptr<RatesFactory_t> flow_field;
    /** @brief Указатель на объект истории работы скважины. */
    const cptr<History_t> history;
  };

} // GPN