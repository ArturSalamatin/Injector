#pragma once

#include <cassert>
#include <vector>

#include <Injector/Grids/Defines.h>

#include <Injector/History/InjectorRegimes.hpp>

#include <Injector/Properties/FlowField.hpp>
#include <Injector/Properties/FaceProperties.hpp>
#include <Injector/Properties/JT_FieldFactory.hpp>

#include <Injector/Model/Hydrodynamic/SomeRatesFactory.hpp>

namespace GPN
{
    namespace GasFaceProperties
    {
        template <
            typename Grid2D_t,
            typename Well_t,
            typename History_t,
            typename Fluid_t,
            typename Hydrodynamics_t>
        struct CompressibleGasRatesFactory
            : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
        {
            using Base = FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
            using Base::first_size;
            using Base::fluid;
            using Base::get_history_record;
            using Base::get_pressure_field;
            using Base::grid2D_rocks;
            using Base::history;
            using Base::second_size;
            using Base::solution;

            CompressibleGasRatesFactory(
                cptr<Hydrodynamics_t> pressure_field,
                const cptr<Grid2D_t> grid2D_rocks,
                const ptr<Well_t> well,
                const ptr<History_t> history,
                const Fluid_t &fluid)
                : Base{pressure_field, grid2D_rocks, well, history, fluid},
                  kh_factor{
                      set_kh_factor(
                          pressure_field->face_permeability.face_vals_axes2,
                          grid2D_rocks->first_coord().control_volumes)}
            {
                const auto &face_permeability{pressure_field->face_permeability};
                assert(face_permeability.face_vals_axes1.rows() == first_size - 1ll);
                assert(face_permeability.face_vals_axes1.cols() == second_size - Grid2D_t::l_margin);
                assert(face_permeability.face_vals_axes2.rows() == first_size);
                assert(face_permeability.face_vals_axes2.cols() == second_size - Grid2D_t::l_margin - 1ll);

                for (auto col{Grid2D_t::l_margin + 1ll}, count{0ll}; col < second_size; ++col, ++count)
                {
                    for (auto row{0ll}; row < kh_factor.rows(); ++row)
                        assert(!std::isnan(kh_factor(row, count)) && !std::isinf(kh_factor(row, count)));
                }
            }

            /// @brief set the flow field at the next time moment
            /// @param t current time moment
            /// @param t_step step to the next time moment
            /// @param T temperature at the entire computation domain (well+rocks)
            void set_flow_field(
                double t, RealType t_step, const auto &T)
            {
                const auto &kh{kh_factor};
                const auto &gas{fluid};
                const auto margin{grid2D_rocks->l_margin};
                assert(margin == 3ll);
                const auto sandface_temperature{
                    (T.col(margin) + T.col(margin - 1ll)).eval()};

                Base::set_flow_field(
                    t, t_step,
                    // rates setter in collector
                    [&kh, &gas, &T](const ptrdiff_t count, const ptrdiff_t col, const auto &P)
                    {
                        // K = rho/mu
                        // kh = 2*pi*h*k
                        const auto K{gas.K((T.col(col - 1ll) + T.col(col)) / 2, (P.col(col - 1ll) + P.col(col)) / 2)};
                        // const auto out{(kh.col(count) * K * (P.col(col - 1ll) - P.col(col))).eval()};
                        // std::cout << "rate:\n" << out.transpose() <<  std::endl;
                        return (kh.col(count) * K * (P.col(col - 1ll) - P.col(col))).eval();
                    },
                    // sandface_pressure setter in well
                    [&sandface_temperature, this](const auto &record, const auto &collector_pressure)
                    {
                        return this->well->get_pressure_at_sandface(record, sandface_temperature, collector_pressure);
                    },
                    // heat_capacity calculator
                    // FaceProperties::HeatCapacityMultiplier<T1,T2>
                    FaceProperties::HeatCapacityMultiplier{
                        [&T, &gas](const auto &collector_pressure, const auto &verticle_flow)
                        {
                            return 1.0;
                        },
                        [&T, &gas](const auto &collector_pressure, const auto &horizontal_flow)
                        {
                            return 1.0;
                        }});
            }

        protected:
            /// @brief for the gas phase it is just permeability,
            /// multiplied by 2*pi*h
            const FaceValuesContainer kh_factor;

        private:
            static auto set_kh_factor(const auto &mobility, const auto &h)
            {
                const auto pi{std::numbers::pi_v<RealType>};
                return FaceValuesContainer{mobility.colwise() * (h * 2.0 * pi)};
            }
        };

    } // FaceProperties
} // GPN
