/**
 * @file horizontalflow_test.cpp
 * @brief Тест горизонтальной фильтрации несжимаемой жидкости в цилиндрическом
 *        коллекторе: проверка монотонности температурного поля и знаков потоков
 *        на гранях контрольных объёмов.
 */
#include <memory>
#include <fstream>
#include <string>
#include <numbers>

#include <Injector/Grids/Defines.h>

#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/Incompressible/IncompressibleRatesFactory.hpp>

#include <Injector/Model/Phases/FluidFactory.hpp>
#include <Injector/Solver/BoundaryConditions.hpp>
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/InitialCondition.hpp>
#include <Injector/Solver/SplittingMethod/Solver.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace Catch;
using namespace Catch::Matchers;

using namespace std;
using namespace GPN;
using namespace GPN::Logs;
using namespace GPN::Grids;
using namespace GPN::Phases;
using namespace GPN::EqSolver;
using namespace GPN::EqSolver::SplittingMethod;

/** @brief Функтор начального условия: начальная температура постоянна по всей области. */
struct FunctorIC : public InitialConditions::ICFunctorBase
{
  FunctorIC(const RealType val)
      : val{val}
  {
  }
  RealType operator()(const ptrdiff_t, const ptrdiff_t, const RealType) const override
  {
    return val;
  }

protected:
  const RealType val;
};

/** @brief Фабрика начального состояния: заполняет поле температуры константным значением val. */
template <typename Grid_t_ptr>
auto ICFactory(RealType t0, const Grid_t_ptr grid, const RealType val)
{
  return State::State2D{State::State2D::FillWithFunctor(*grid, FunctorIC{val}, t0)};
}

/** @brief Функтор граничного условия второго рода: задаёт тепловой поток
 *         через западную и восточную грани контрольного объёма скважины. */
struct FunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
{
  using Grid2D_t = Grids::StructuredCylinderGrid2DAxisymmetric;
  using ConvectionFieldFactory_t =
      GPN::FaceProperties::HorizontalRatesFactory<
          Grid2D_t, PhaseProperties>;

  FunctorBC(
      const RealType inlet_temp,
      const Logs::IsPermeable &is_permeable,
      const ConvectionFieldFactory_t &flow_field, // volumetric flow rate
      const cptr<Grid2D_t> grid_ptr)
      : inlet_temp{inlet_temp},
        flow_field{flow_field},
        is_permeable{is_permeable},
        grid_ptr{grid_ptr}
  {
  }

  BC_descriptor operator()(const ptrdiff_t z_id, const RealType r, const RealType,
                      const BCType bc_type) const override
  {
    assert(bc_type == BCType::second);
    if (r == grid_ptr->second_coord().dual_front())
    {
      return BC_descriptor::BC_II(flow_field.get_heat_flow_in_axes2()(z_id, 0ll) * inlet_temp);
    }

    if (r == grid_ptr->second_coord().dual_back())
    {
      return BC_descriptor::BC_II(0.0);
    }
    
    throw std::runtime_error("Wrong r-node value is set.");
  }

  BC_descriptor operator()(const RealType, const ptrdiff_t, const RealType,
                      const BCType bc_type) const override
  {
    assert(bc_type == BCType::second);    
    return BC_descriptor::BC_II(0.0);
  //  return 0.0;
  }

protected:
  RealType inlet_temp;
  const ConvectionFieldFactory_t &flow_field;
  const Logs::IsPermeable &is_permeable;
  const cptr<Grid2D_t> grid_ptr;
};

using VR = std::vector<RealType>;

/*START*/
// input parameters
/*fluid*/
RealType viscosity{6e-4}, density{1}, capacity{1}, heat_conductivity{0.6};
/*collector*/
const RealType rMin{1 / (2 * numbers::pi)}, rMax{1.0}, zTop{0.0}; // m
const std::ptrdiff_t rNodes{41ull};
const std::ptrdiff_t nLayers{3ull};
const VR thickness(nLayers, 1.0); // each layer is 1m thick

// hydrodynamic logs
VR is_permeable_stencils(nLayers, 1.0);
LogValuesContainer porosity_stencils{LogValuesContainer::Constant(nLayers, 1.0)};
const VR permeability_stencils(nLayers, 0.5);

// heat logs
const LogValuesContainer solid_heatconductivity_stencils{LogValuesContainer::Constant(nLayers, 0.0)};
const LogValuesContainer solid_density_stencils{LogValuesContainer::Constant(nLayers, 3.9 /*should be 2600 in SI*/)};
const LogValuesContainer solid_specific_heatcapacity_stencils{LogValuesContainer::Constant(nLayers, 1.0 /*should be 770 in SI*/)};
/*temporal grid*/
const std::ptrdiff_t time_steps_nmbr{5ull};
const RealType t0{0.0};      // initial time moment
const RealType t1{t0 + 0.1}; // s
const RealType time_step{(t1 - t0) / time_steps_nmbr};
const VR time_intervals(time_steps_nmbr, time_step);
const VR t_stencils(
    Grids::Factory::generate_dual_grid_stencils_from_steps(
        t0, time_intervals));
/*temperatures*/
const RealType well_rate{1}; // m^3/s
const RealType initial_temperature{0.0};
const RealType inlet_temperature{1.0};
/*END*/

/** @brief Тест горизонтальной фильтрации: после нескольких шагов по времени
 *         температура монотонно убывает от скважины к контуру питания,
 *         вертикальные потоки равны нулю, горизонтальные — неотрицательны. */
TEST_CASE("horizontalflow_test")
{
  // make grid2D
  const auto grid2D{
      Grids::CylinderGridFactory::create(
          Grids::Factory::generate_dual_grid_stencils_from_steps(
              zTop, thickness),
          Grids::Factory::generate_dual_grid_stencils_uniform(
              Segment{rMin, rMax}, rNodes))};
  const auto &grid_z{grid2D->first_coord()};

  is_permeable_stencils[nLayers / 2] = 0.0;
  porosity_stencils(nLayers / 2) = 0.0;

  const Logs::Porosity porosity{
      PorosityFactory::create(porosity_stencils, is_permeable_stencils, grid_z)};

  // make fluid
  const PhaseProperties water{
      FluidFactory::create_water(
          Viscosity{viscosity},
          Density{density},
          SpecificHeatCapacity{capacity},
          GPN::HeatConductivity{heat_conductivity})};

  const Logs::Rocks::IsPermeableLog hydrodynamics_logs{
      is_permeable_stencils,
      grid_z};

  const Logs::Rocks::HeatSolidLogs heat_solid_logs{
      solid_density_stencils,
      solid_specific_heatcapacity_stencils,
      solid_heatconductivity_stencils,
      grid_z};
  const Logs::Rocks::HeatLogs heat_logs{
      heat_solid_logs, porosity, water};

  const Properties::Rocks::HeatProps heat_props{
      heat_logs, grid2D};

  const FaceProperties::Rocks::HeatFaceProps heat_face_props{
      heat_props, grid2D};

  // rates field factory
  GPN::FaceProperties::HorizontalRatesFactory rates_factory{
      well_rate, water,
      grid2D, hydrodynamics_logs.is_permeable};

  // initial condition
  const auto initial_state{ICFactory(t0, grid2D, initial_temperature)};
  // boundary conditions
  const GPN::BoundaryConditions::GeneralBC bc{
      grid2D,
      std::make_shared<FunctorBC>(
          inlet_temperature, hydrodynamics_logs.is_permeable, rates_factory, grid2D),
      BoundaryConditions::GeneralBC::BoundaryCondition::second};
  // solver
  Solver solver{
      heat_face_props.medium_heat_conductivity,
      grid2D,
      heat_props.medium_vol_heatcapacity,
      rates_factory, initial_state,
      bc, t0};

  // assert solution
  const double tol = 1E-15;
  for (size_t t_step{0ll}; t_step < time_intervals.size(); ++t_step)
  {
    solver.advance(time_intervals[t_step]);
    solver.save_state();
  }

  const auto &v1 = rates_factory.get_heat_flow_in_axes1();
  for (auto col{0ll}; col < v1.cols(); ++col)
    for (auto row{0ll}; row < v1.rows(); ++row)
      CHECK(v1(row, col) == 0.0);

  const auto &v2 = rates_factory.get_heat_flow_in_axes2();
  for (auto col{0ll}; col < v2.cols(); ++col)
    for (auto row{0ll}; row < v2.rows(); ++row)
      CHECK(((v2(row, col) > 0.0) || ((v2(row, col) == 0.0) && (hydrodynamics_logs.is_permeable.log_vals(row) == 0.0))));

  const auto &[times, states] = solver.solution();
  for (size_t i{0ll}; i < times.size(); ++i)
  {
    const auto &state = states[i];
    for (auto row{0ll}; row < state.rows(); ++row)
    {
      CHECK(state(row, 0ll) <= inlet_temperature);
      for (auto col{1ll}; col < state.cols(); ++col)
      {
        CHECK(state(row, col) <= inlet_temperature);
        CHECK(state(row, col) <= state(row, col - 1ll));
      }
    }
  }

  //for (auto i{0ull}; i < times.size(); ++i)
  {
    std::string path{std::string{"T_end_horflow.txt"}};
    std::ofstream f{path};

    f << states.back().cur_state << endl << endl;

    f << rates_factory.get_heat_flow_in_axes2() << endl << endl;
    
    f << rates_factory.get_heat_flow_in_axes1() << endl << endl;

    f.close();
  }
}