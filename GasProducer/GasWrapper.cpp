#include <vector>
#include <cmath>
#include <memory>
#include <numbers>
#include <fstream>
#include <iostream>
#include <filesystem>

#include <GasProducer/GasWrapper.h>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids2D.hpp>
#include <Injector/Grids/GridsFactory.hpp>
#include <Injector/Grids/GridRefiners.hpp>
#include <Injector/Grids/Map/Grids2DMap.hpp>

#include <Injector/Model/ExtrudedCasingFactory.hpp>

#include <Injector/Model/Well/Well.hpp>
#include <Injector/Model/Well/WellHoles.hpp>
#include <Injector/Model/Well/WellFactory.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>
#include <Injector/Model/Well/GasWell/WellReservoirFlowProfileControl.hpp>
// #include <Injector/Model/Well/GasWell/WellBottomHolePressureControl.hpp>
// #include <Injector/Model/Well/GasWell/WellBottomHoleRateControl.hpp>
#include <Injector/Model/Completion.hpp>
#include <Injector/Model/Collector/GasCollector.hpp>
#include <Injector/Model/Heat/HeatBoundaryConditions.hpp>

#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasFluid.hpp>
#include <Injector/Model/Hydrodynamic/Compressible/Gas/CompressibleGasRatesFactory.hpp>

#include <Injector/Properties/Logs.hpp>

#include <Injector/History/History.hpp>

// #include <Injector/Model/Heat/HeatBoundaryConditions.hpp>

// #include <Injector/Properties/Factory.hpp>
// #include <Injector/Properties/FlowField.hpp>
// #include <Injector/Solver/BoundaryConditions.hpp>
// #include <Injector/Solver/State2D.hpp>
// #include <Injector/Solver/InitialCondition.hpp>
// #include <Injector/Solver/FullImplicit/Solver.hpp>
// #include <Injector/Solver/SolverManager.hpp>

#include <tests/includes/get_completion.hpp>
#include <tests/includes/make_geotherma.hpp>
#include <tests/includes/transfer_to_eigen.hpp>
#include <tests/includes/make_r_stencils.hpp>
#include <tests/includes/set_is_permeable_stencils.hpp>
#include <tests/includes/IC_BC.hpp>
#include <tests/includes/make_gas.hpp>
#include <tests/includes/make_history.hpp>

#include <tests/includes/set_is_permeable_stencils.hpp>
#include <tests/includes/make_pressure_field_manager.hpp>
#include <tests/includes/make_temperature_field_manager.hpp>
#include <tests/includes/make_well.hpp>
#include <tests/includes/make_core_logs.hpp>
#include <tests/includes/make_grid2D.hpp>
#include <tests/includes/make_cross_flow.hpp>
#include <tests/includes/get_completion.hpp>

#include <Eigen/Core>

#include <nlohmann/json.hpp>

using namespace std;

using json = nlohmann::json;

using namespace GPN;
using namespace GPN::CrossFlow;
using namespace GPN::Phases;
using namespace GPN::Completion;
using namespace GPN::Hydrodynamic;
// using namespace GPN::Wells::ResFlowProfileControl;
// using namespace GPN::Wells::BotHolePresControl;
using namespace GPN::EqSolver;
using namespace GPN::EqSolver::FullImplicit;

namespace fs = std::filesystem;

namespace GasProducer
{
    template <typename Well_t>
    struct WrapperFactory
    {
        static void choose_well(const json &data)
        {

            cout << "Initialization is started." << endl;

            /*grid overall*/
            const auto grid2D{make_cylinder_grid2D(data)};
            const auto &grid_z{grid2D->first_coord()};
            const auto &grid_r{grid2D->second_coord()};
            const auto &cell_thickness{grid2D->first_coord().volumes()};
            /*grid collector*/
            const auto grid2D_rocks{make_cylinder_grid2D_rocks(grid2D)};
            constexpr auto left_margin{3ll};
            const auto &grid_rocks_z{grid2D_rocks->first_coord()};
            const auto &grid_rocks_r{grid2D_rocks->second_coord()};
            /*collector*/
            /*hydro*/
            const auto core_logs{make_core_logs(data, grid_z)};
            const auto &is_permeable{core_logs.is_permeable};
            const auto &porosity{core_logs.porosity};
            const auto &permeability{core_logs.permeability};
            const auto &ext_pressure{core_logs.ext_pressure};
            /*completion*/
            const auto extr_completion{get_extr_completion(data)};
            /*heat*/
            const auto core_heat_logs{make_core_heat_logs(data, core_logs)};
            const auto &solid_density{core_heat_logs.solid_density};
            const auto &solid_specific_heatcapacity{core_heat_logs.solid_specific_heatcapacity};
            const auto &solid_heat_conductivity{core_heat_logs.solid_heat_conductivity};
            const auto &solid_vol_heatcapacity{core_heat_logs.solid_vol_heatcapacity};
            /*cross flows*/
            const auto cross_flows{make_cross_flow(data, core_logs)};

            cout << "Initialization is finished." << endl;
            cout << "Simulation is started." << endl;
            cout << "Please wait..." << endl;
#pragma region
            /*history*/
            const auto start_time{read_start_time(data)};
            const auto history{make_history_ptr(data)};
            /*fluid*/
            const PhasePointProperties::PointGas gas{make_point_gas(data)};
            /*temperature container*/
            const auto geotherma{make_geotherma_uptr(data, grid_z)};
            auto initial_temperature_ptr{make_temperature_field_ptr(data, geotherma, grid2D)};
            auto initial_temperature{*initial_temperature_ptr};
            auto &overall_temperature{initial_temperature.cur_state};
            auto collector_temperature{grid2D_rocks->map(overall_temperature)};
            /*pressure container*/
            auto initial_pressure_ptr{make_pressure_field_ptr(data, ext_pressure, grid2D)};
            auto initial_pressure{*initial_pressure_ptr};
            auto &overall_pressure{initial_pressure.cur_state};
            auto collector_pressure{grid2D_rocks->map(overall_pressure)};
            /*collector data factory*/
            const CollectorDataFactory<
                PhasePointProperties::PointGas, GPN::Grids::CylinderGridRock>
                collector_data_factory{
                    gas, core_logs, grid2D_rocks,
                    overall_temperature, overall_pressure};
            const auto &collector_porosity_field{collector_data_factory.porosity_field()};
            const auto &collector_permeability_field{collector_data_factory.permeability_field()};
            const auto &collector_permeability_face_area_axes2{collector_data_factory.permeability_face_area_axes2()};
            /*collector heat data factory*/
            const CollectorHeatDataFactory<
                PhasePointProperties::PointGas, Grids::StructuredCylinderGrid2DAxisymmetric>
                collector_heat_data_factory{
                    gas, core_logs, core_heat_logs, extr_completion, grid2D,
                    overall_temperature, overall_pressure};

            /*well*/
            const auto well{
                make_well<GasWells::ResFlowProfileControl::
                              WellReservoirFlowProfileControl>(
                    core_logs, cross_flows,
                    history, gas, grid2D_rocks,
                    overall_temperature, overall_pressure)};
            /*pressure field*/
            auto ptr_pressure_field{
                make_pressure_field_manager<GasHydrodynamic::
                                                CompressibleGasField>(
                    start_time, collector_data_factory,
                    well, history, grid2D_rocks,
                    overall_temperature, overall_pressure)};
            using CompressibleGasField_t = std::decay_t<decltype(*ptr_pressure_field)>;
            auto &pressure_field{*ptr_pressure_field};
            /*rates field factory*/
            auto ptr_rates_factory{
                make_rates_field_manager<GasFaceProperties::
                                             CompressibleGasRatesFactory>(
                    ptr_pressure_field,
                    grid2D_rocks, well, history, gas)};
            using GasRatesFactory_t = std::decay_t<decltype(*ptr_rates_factory)>;
            auto &rates_factory{*ptr_rates_factory};
            /*temperature boundary conditions*/
            const GPN::Heat::HeatBC bc{
                grid2D,
                std::make_shared<GPN::FunctorBC<
                    History,
                    CompressibleGasField_t,
                    GasRatesFactory_t>>(
                    history, ptr_rates_factory, *geotherma, grid2D),
                ptr_rates_factory};
            /*temperature field manager*/
            auto ptr_temperature_field{
                make_temperature_field_manager(
                    start_time, collector_heat_data_factory,
                    ptr_rates_factory, bc, history, grid2D,
                    overall_temperature, overall_pressure)};
            auto &temperature_field{*ptr_temperature_field};

            const auto &time_intervals{history->time_steps};
            const auto numerical_step{read_minor_step(data)};
            RealType cur_time{start_time};

            // SolverManager solver_manager{history, ptr_rates_factory, ptr_temperature_field};

            for (auto t_step{0ll}; t_step < history->time_steps.size(); ++t_step)
            {
                history->advance();
                auto internal_step_count{
                    static_cast<size_t>(
                        std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
                if (internal_step_count % 2 == 0)
                    ++internal_step_count;
                const RealType step{time_intervals[t_step] / internal_step_count};
                const auto record{history->get_current_record()};

                for (auto id{0ull}; id < internal_step_count; ++id, cur_time += step)
                {
                    const auto t{cur_time + step};
                    // const auto &P_prev{pressure_field.current_pressure().values()};
                    const auto &overall_pressure{ptr_pressure_field->current_pressure().values()};
                    const auto &overall_temperature{initial_state.cur_state};
                    pressure_field.set_temperature_field(cur_time, initial_temperature_ptr->cur_state);
                    rates_factory.set_flow_field(cur_time, step,
                                                 overall_temperature,
                                                 overall_pressure);
                }
            }

            // saved temperature in computation domain
            // const auto &[times, states] = solver.solution();

            // saved pressure in layers
            const auto &[p_times, p_states] = ptr_rates_factory->solution;
            // saved rates in layers
            const auto &[q_times, q_states] = ptr_rates_factory->rates;
            // saved data in well
            const auto &well_data{well->solution1D};
            const auto &w_times{well_data.times};

            if (!fs::is_directory("output") || !fs::exists("output")) // Check if src folder exists
            {
                fs::create_directory("output"); // create src folder
            }
            if (!fs::is_directory("output/pressure") || !fs::exists("output/pressure")) // Check if src folder exists
            {
                fs::create_directory("output/pressure"); // create src folder
            }
            if (!fs::is_directory("output/rate") || !fs::exists("output/rate")) // Check if src folder exists
            {
                fs::create_directory("output/rate"); // create src folder
            }
            if (!fs::is_directory("output/well") || !fs::exists("output/well")) // Check if src folder exists
            {
                fs::create_directory("output/well"); // create src folder
            }

            try
            {
                ifstream f("separators.json");
                json data = json::parse(f);

                const auto sep{data["coeff_sep"].get<std::string>()};

                // insert sandface in a proper position
                const auto &grid_r{grid2D->second_coord()};
                const auto size{grid_r.dual_size()};

                const Eigen::IOFormat commaFmt(Eigen::FullPrecision, Eigen::DontAlignCols, sep, "\n", "", "", "", "");
                for (auto z{0ll}, layer_id{0ll}; z < grid2D->first_coord().mesh_size(); ++z)
                {
                    MeshNodesContainerT grid{MeshNodesContainerT::Zero(grid_r.dual_size())};
                    grid.tail(grid2D->second_coord().mesh_size()) = grid_r.mesh_nodes;
                    grid.head(3ll) = grid_r.mesh_nodes.head(3ll);
                    grid(3ll) = completion.sandface_radius(z);

                    if (core_logs.is_permeable(z) == 1.0)
                    {
                        // { // temperature in layers
                        //     ofstream f{std::string{"output/t_layer_"} + std::to_string(layer_id) + std::string{".csv"}};

                        //     // print time ids
                        //     f << sep;
                        //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                        //         f << sep << t;
                        //     f << '\n';

                        //     // print time moments
                        //     f << sep << sep << transfer_to_eigen(times).transpose().format(commaFmt) << '\n';

                        //     // prepare data to print
                        //     GridNodeValues2D out_tt{GridNodeValues2D::Zero(size, (ptrdiff_t)times.size() + 2ll)};
                        //     out_tt.col(0ll) = grid_r.dual_nodes.transpose();
                        //     out_tt.col(1ll) = grid.transpose();
                        //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                        //     {
                        //         MeshNodesContainer out_t{MeshNodesContainer::Zero(size)};
                        //         const auto T{states[t].cur_state.row(z).transpose()};
                        //         out_t.head(3ll) = T.head(3ll);
                        //         out_t.tail(size - 3ll) = T.tail(size - 3ll);
                        //         out_t(3ll) = (out_t(2ll) + out_t(4ll)) / 2.0;

                        //         out_tt.col(t + 2ll) = out_t;
                        //     }
                        //     // print prepared data
                        //     f << out_tt.format(commaFmt) << '\n';

                        //     f.close();
                        // }
                        { // pressure in layers
                            ofstream f{std::string{"output/pressure/p_layer_"} + std::to_string(layer_id) + std::string{".csv"}};

                            // print time ids
                            f << sep;
                            for (auto t{0ll}; t < (ptrdiff_t)p_times.size(); ++t)
                                f << sep << t;
                            f << '\n';

                            // print time moments
                            f << sep << sep << transfer_to_eigen(p_times).transpose().format(commaFmt) << '\n';

                            // prepare data to print
                            GridNodeValues2D out_pp{GridNodeValues2D::Zero(size, (ptrdiff_t)p_times.size() + 2ll)};
                            out_pp.col(0ll) = grid_r.dual_nodes.transpose();
                            out_pp.col(1ll) = grid.transpose();
                            for (auto t{0ll}; t < (ptrdiff_t)p_times.size(); ++t)
                            {
                                MeshNodesContainer out_p{MeshNodesContainer::Zero(size)};
                                const auto P{p_states[t].cur_state.row(z).transpose()};
                                out_p.head(3ll) = P.head(3ll);
                                out_p.tail(size - 3ll) = P.tail(size - 3ll);
                                out_p(3ll) = out_p(2ll);

                                out_pp.col(t + 2ll) = out_p;
                            }
                            // print prepared data
                            f << out_pp.format(commaFmt) << '\n';
                            f.close();
                        }

                        { // rates in layers
                            ofstream f{std::string{"output/rate/q_layer_"} + std::to_string(layer_id) + std::string{".csv"}};

                            // print time ids
                            for (auto t{0ll}; t < (ptrdiff_t)q_times.size(); ++t)
                                f << sep << t;
                            f << '\n';

                            // print time moments
                            f << sep << transfer_to_eigen(q_times).transpose().format(commaFmt) << '\n';

                            // prepare data to print
                            const auto &grid_r{grid_rocks_r};
                            const auto size_r{grid_r.dual_size()};
                            GridNodeValues2D out_qq{GridNodeValues2D::Zero(size_r, (ptrdiff_t)q_times.size() + 1ll)};
                            out_qq.col(0ll) = grid_r.dual_nodes.transpose();
                            for (auto t{0ll}; t < (ptrdiff_t)q_times.size(); ++t)
                            {
                                const auto Q{q_states[t].cur_state.row(z).transpose()};
                                out_qq.col(t + 1ll) = Q;
                            }
                            // print prepared data
                            f << out_qq.format(commaFmt) << '\n';
                            f.close();
                        }
                        ++layer_id;
                    }
                }

                // well rfp
                {
                    const auto size_z{grid_rocks_z.mesh_size()};
                    ofstream f{std::string{"output/well/rfp.csv"}};
                    // print time ids
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        f << sep << t;
                    f << '\n';

                    // print time moments
                    f << sep << transfer_to_eigen(w_times).transpose().format(commaFmt) << '\n';

                    // prepare data to print
                    GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)w_times.size() + 1ll)};
                    out_tt.col(0ll) = grid_rocks_z.mesh_nodes;
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        out_tt.col(t + 1ll) = well_data.rfp[t].cur_state;
                    // print prepared data
                    f << out_tt.format(commaFmt) << '\n';
                    f.close();
                }
                // well wfp
                {
                    const auto size_z{grid_rocks_z.mesh_size()};
                    ofstream f{std::string{"output/well/wfp.csv"}};
                    // print time ids
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        f << sep << t;
                    f << '\n';

                    // print time moments
                    f << sep << transfer_to_eigen(w_times).transpose().format(commaFmt) << '\n';

                    // prepare data to print
                    GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)w_times.size() + 1ll)};
                    out_tt.col(0ll) = grid_rocks_z.mesh_nodes;
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        out_tt.col(t + 1ll) = well_data.wfp[t].cur_state;
                    // print prepared data
                    f << out_tt.format(commaFmt) << '\n';
                    f.close();
                }
                // well verticle_cement_flow
                {
                    const auto size_z{grid_rocks_z.dual_size()};
                    ofstream f{std::string{"output/well/verticle_cement_flow.csv"}};
                    // print time ids
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        f << sep << t;
                    f << '\n';

                    // print time moments
                    f << sep << transfer_to_eigen(w_times).transpose().format(commaFmt) << '\n';

                    // prepare data to print
                    GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)w_times.size() + 1ll)};
                    out_tt.col(0ll) = grid_rocks_z.dual_nodes;
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        out_tt.col(t + 1ll) = well_data.verticle_cement_flow[t].cur_state;
                    // print prepared data
                    f << out_tt.format(commaFmt) << '\n';
                    f.close();
                }
                // well verticle_well_flow
                {
                    const auto size_z{grid_rocks_z.dual_size()};
                    ofstream f{std::string{"output/well/verticle_well_flow.csv"}};
                    // print time ids
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        f << sep << t;
                    f << '\n';

                    // print time moments
                    f << sep << transfer_to_eigen(w_times).transpose().format(commaFmt) << '\n';

                    // prepare data to print
                    GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)w_times.size() + 1ll)};
                    out_tt.col(0ll) = grid_rocks_z.dual_nodes;
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        out_tt.col(t + 1ll) = well_data.verticle_well_flow[t].cur_state;
                    // print prepared data
                    f << out_tt.format(commaFmt) << '\n';
                    f.close();
                }
                // well_pressure
                {
                    const auto size_z{grid_rocks_z.mesh_size()};
                    ofstream f{std::string{"output/well/well_pressure.csv"}};
                    // print time ids
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        f << sep << t;
                    f << '\n';

                    // print time moments
                    f << sep << transfer_to_eigen(w_times).transpose().format(commaFmt) << '\n';

                    // prepare data to print
                    GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)w_times.size() + 1ll)};
                    out_tt.col(0ll) = grid_rocks_z.mesh_nodes;
                    for (auto t{0ll}; t < (ptrdiff_t)w_times.size(); ++t)
                        out_tt.col(t + 1ll) = well_data.well_pressure[t].cur_state;
                    // print prepared data
                    f << out_tt.format(commaFmt) << '\n';
                    f.close();
                }
                // well point
                {
                    ofstream f{std::string{"output/well/well_bottom_data.csv"}};
                    // print prepared data
                    f << well->solutionPoint.output().format(commaFmt) << '\n';
                    f.close();
                }

                const auto size_z{grid_z.mesh_size()};
                // {
                //     ofstream f{std::string{"output/well_temperature.csv"}};
                //     // print time ids
                //     f << sep;
                //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                //         f << sep << t;
                //     f << '\n';

                //     // print time moments
                //     f << sep << sep << transfer_to_eigen(times).transpose().format(commaFmt) << '\n';

                //     // prepare data to print
                //     GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)times.size() + 2ll)};
                //     out_tt.col(0ll) = grid_z.dual_nodes.tail(size_z);
                //     out_tt.col(1ll) = grid_z.mesh_nodes;
                //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                //         out_tt.col(t + 2ll) = states[t].cur_state.col(0ll);
                //     // print prepared data
                //     f << out_tt.format(commaFmt) << '\n';
                //     f.close();
                // }

                // {
                //     ofstream f{std::string{"output/cement_temperature.csv"}};
                //     // print time ids
                //     f << sep;
                //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                //         f << sep << t;
                //     f << '\n';
                //     // print time moments
                //     f << sep << sep << transfer_to_eigen(times).transpose().format(commaFmt) << '\n';
                //     // prepare data to print
                //     GridNodeValues2D out_tt{GridNodeValues2D::Zero(size_z, (ptrdiff_t)times.size() + 2ll)};
                //     out_tt.col(0ll) = grid_z.dual_nodes.tail(size_z);
                //     out_tt.col(1ll) = grid_z.mesh_nodes;
                //     for (auto t{0ll}; t < (ptrdiff_t)times.size(); ++t)
                //     {
                //         out_tt.col(t + 2ll) = states[t].cur_state.col(2ll);
                //     }
                //     f << out_tt.format(commaFmt) << '\n';
                //     f.close();
                // }

                // print grids
                {
                    ofstream f{std::string{"output/z_grid.csv"}};
                    f << grid_z.mesh_nodes.format(commaFmt) << '\n';
                    f.close();
                }
                {
                    ofstream f{std::string{"output/r_grid.csv"}};
                    f << grid_r.mesh_nodes.format(commaFmt) << '\n';
                    f.close();
                }
                {
                    ofstream f{std::string{"output/geotherma.csv"}};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << initial_state.cur_state.col(0ll).transpose().format(commaFmt) << '\n';
                    f.close();
                }
                {
                    ofstream f{std::string{"output/casing_radius_pos.csv"}};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion.radial_node_position().transpose().format(commaFmt) << '\n';
                    f.close();
                }
                {
                    ofstream f{std::string{"output/flow-props.csv"}};
                    const auto ring{MaterialType::Flow};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].density().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].specific_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].volumetric_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].heat_conductivity().transpose().format(commaFmt) << '\n';

                    f << extr_completion[ring].inner_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].outer_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].thickness.transpose().format(commaFmt) << '\n';

                    f.close();
                }
                {
                    ofstream f{std::string{"output/tube-props.csv"}};
                    const auto ring{MaterialType::Tube};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].density().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].specific_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].volumetric_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].heat_conductivity().transpose().format(commaFmt) << '\n';

                    f << extr_completion[ring].inner_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].outer_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].thickness.transpose().format(commaFmt) << '\n';

                    f.close();
                }
                {
                    ofstream f{std::string{"output/annulus-props.csv"}};
                    const auto ring{MaterialType::Annulus};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].density().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].specific_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].volumetric_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].heat_conductivity().transpose().format(commaFmt) << '\n';

                    f << extr_completion[ring].inner_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].outer_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].thickness.transpose().format(commaFmt) << '\n';

                    f.close();
                }
                {
                    ofstream f{std::string{"output/column-props.csv"}};
                    const auto ring{MaterialType::Column};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].density().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].specific_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].volumetric_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].heat_conductivity().transpose().format(commaFmt) << '\n';

                    f << extr_completion[ring].inner_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].outer_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].thickness.transpose().format(commaFmt) << '\n';

                    f.close();
                }
                {
                    ofstream f{std::string{"output/cement-props.csv"}};
                    const auto ring{MaterialType::Cement};
                    f << grid_z.mesh_nodes.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].density().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].specific_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].volumetric_heat_capacity().transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].heat_conductivity().transpose().format(commaFmt) << '\n';

                    f << extr_completion[ring].inner_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].outer_radius.transpose().format(commaFmt) << '\n';
                    f << extr_completion[ring].thickness.transpose().format(commaFmt) << '\n';

                    f.close();
                }
            }
            catch (const std::exception &e)
            {
                std::cerr << e.what() << '\n';
            }
#pragma endregion
        }
    };

    Wrapper::Wrapper(const json &data)
    {
        const std::string control_type{data["history"].value<std::string>("control_type", "RFP")};
        if (control_type == "RFP")
        {
            std::cout << "Reservoir flow profile is used as well control condition...\n";
            using Well_t = GPN::GasWells::ResFlowProfileControl::WellReservoirFlowProfileControl<
                History, PhaseFieldProperties::FieldGas, Grids::CylinderGridRock, CrossFlows>;
            WrapperFactory<Well_t>::choose_well(data);
        }
        // else if (control_type == "bottomhole_pressure")
        // {
        //     std::cout << "Bottomhole pressure is used as well control condition...\n";
        //     using Well_t = GPN::GasWells::BotHolePresControl::WellBottomHolePressureControl<History, PhaseFieldProperties::FieldGas, Grids::CylinderGridRock, CrossFlows>;
        //     WrapperFactory<Well_t>::choose_well(data);
        // }
        // else if (control_type == "bottomhole_rate")
        // {
        //     std::cout << "Bottomhole rate is used as well control condition...\n";
        //     using Well_t = GPN::GasWells::BotHoleRateControl::WellBottomHoleRateControl<History, PhaseFieldProperties::FieldGas, Grids::CylinderGridRock, CrossFlows>;
        //     WrapperFactory<Well_t>::choose_well(data);
        // }
        else
            throw std::runtime_error("Incorrect well control type.");
    }

    std::vector<RealType> Wrapper::get_times() const
    {
        return time;
    }

    Wrapper::~Wrapper()
    {
    }
} // GasWrapper