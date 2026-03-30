#pragma once

#include <numbers>
#include <cassert>

#include <Injector/Properties/Logs.hpp>
#include <Injector/Model/Collector/LiquidCollector.hpp>
#include <Injector/Model/Hydrodynamic/SomeFluidField.hpp>

namespace GPN
{
    namespace Hydrodynamic
    {
        template <
            template <typename, typename> typename CollectorDataFactory_t,
            typename Grid2D_Rocks_t, typename Fluid_t,
            typename Well_t, typename History_t>
        struct IncompressibleFluidField
            : public Hydrodynamic::SomeFluidField<
                  CollectorDataFactory_t,
                  Grid2D_Rocks_t, Fluid_t, Well_t, History_t>
        {
            using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
            using Base = Hydrodynamic::SomeFluidField<
                CollectorDataFactory_t, Grid2D_Rocks_t, Fluid_t, Well_t, History_t>;
            using Base::grid2D;
            using Base::P;
            using Base::P_prev;
            using Base::well;

            IncompressibleFluidField(
                const RealType start_time,
                const auto /*CollectorDataFactory<Fluid_t, Grid2D_Rocks_t>*/ &
                    collector_data_factory,
                const Well_t &well,
                const cptr<History_t> history,
                const cptr<Grid2D_Rocks_t> grid2D_rocks,
                const GridNodeValues2D &overall_temperature,
                GridNodeValues2D &overall_pressure)
                : Base{
                      start_time,
                      collector_data_factory,
                      well, history, grid2D_rocks,
                      overall_temperature, overall_pressure},
                  ext_pressure{Base::collector_data_factory.ext_pressure_log()},
                  auxillary_term{set_auxillary_term(
                      Base::fluid, collector_data_factory.permeability_log(),
                      grid2D_rocks)},
                  first_size{
                      grid2D_rocks->grid2D->first_coord().mesh_size()},
                  second_size{
                      grid2D_rocks->grid2D->second_coord().mesh_size()}
            {
            }

            template <
                typename HistoryRecord_t,
                typename Functor2_t>
            void set_pressure_field(
                const RealType time_step,
                const HistoryRecord_t &history_record,
                Functor2_t &&sandface_pressure)
            {
                // copy by value, rather then by reference
                Base::P_prev = Base::P;
                const StepPropertyContainer RFP{well.get_RFP(history_record)};
                // set pressure in reservoir according to analytical formulas
                Base::P.rightCols(second_size - Grid2D_Rocks_t::l_margin) =
                    ((auxillary_term.colwise() * RFP).colwise() + ext_pressure.log_vals).eval();
                // get pressure at the sandface
                Base::P.leftCols(Grid2D_Rocks_t::l_margin).colwise() =
                    sandface_pressure(history_record, Base::grid2D_rocks->map(P));

                Base::set_time(time_step, history_record);
            }
            
            const auto get_rock_pressure() const
            {
                return GridNodeValues2D{Base::grid2D_rocks->map(P)};
            }

        private:
            const Logs::ExternalPressure &ext_pressure;
            const CellNodesContainer2D auxillary_term;
            const ptrdiff_t first_size, second_size;

            static GridNodeValues2D set_auxillary_term(
                const auto &fluid,
                const auto &permeability,
                const auto grid2D_rocks)
            {
                const auto pi{std::numbers::pi_v<RealType>};
                const auto area{(2.0 * pi) * grid2D_rocks->first_coord().volumes()};
                const auto &r_grid{grid2D_rocks->second_coord()};
                const auto r_max{r_grid.mesh_back()};
                // const auto r_min{r_grid.dual_front()}; // sandface

                const auto &r_nodes{r_grid.mesh_nodes};

                const StepPropertyContainer temp1{(-fluid.viscosity) * (r_nodes / r_max).log()};
                StepPropertyContainer temp2{1.0 / (area * permeability.log_vals)};

                // account for layers with zero permeability
                for (auto row{0ll}; row < permeability.size(); ++row)
                    if (permeability(row) == 0.0)
                        temp2(row) = 0.0;

                const GridNodeValues2D temp{(temp2.matrix() * temp1.transpose().matrix()).array()};

                assert(temp.rows() == grid2D_rocks->first_coord().mesh_size());
                assert(temp.cols() == grid2D_rocks->second_coord().mesh_size());

                return temp;
            }
        };
    } // Hydrodynamic
} // GPN