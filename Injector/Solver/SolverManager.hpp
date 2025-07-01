#pragma once

#include <limits>

#include <Injector/History/History.hpp>
#include <Injector/Solver/SplittingMethod/Solver.hpp>

namespace GPN
{
    namespace EqSolver
    {
        template <
            typename Solver_t>
        struct SolverManager
        {
            SolverManager(
                const History &history,
                cptr<Solver_t> solver)
                : history{history},
                  solver{solver}
            {
            }

            void run(RealType numerical_step = std::numeric_limits<RealType>::max())
            {
                const auto &time_intervals{history.time_steps};
                // loop over the History entries
                for (ptrdiff_t t_step{0ll}; t_step < time_intervals.size(); ++t_step)
                {
                    // calculate the accurate time step
                    size_t internal_step_count{
                        static_cast<size_t>(
                            std::abs(std::ceil(time_intervals[t_step] / numerical_step)))};
                    RealType step{time_intervals[t_step] / internal_step_count};
                    // loop within the histroy entry
                    // with the numerical scheme time step
                    for (size_t id{0ull}; id < internal_step_count; ++id)
                    {
                        solver->advance(step);

                        // verify matricies
                        {
                            const RealType tol{1e-12};
                            const auto capacity{solver->time_factor.Divide(step / 2.0).eval()};
                            {
                                const auto &splitX{solver->splitX_matrix};
                                const auto &splitX_lap{solver->splitX.LaplaceTerms()};
                                for (auto m_id{0ull}; m_id < splitX.size(); ++m_id)
                                {
                                    const auto &matrix = splitX[m_id];
                                    const auto &matrix_lap{splitX_lap[m_id]};
                                    const auto &axes2_flow{solver->convection_factory.get_flow_in_axes2().row(m_id).eval()};

                                    for (auto row{0ll}; row < matrix.rows(); ++row)
                                    {
                                        if (row > 0ll)
                                        {
                                            const auto flow{axes2_flow(row)};
                                            const auto val1{
                                                // account for the Laplace term
                                                matrix_lap.coeff(row, row - 1ll)
                                                // account for the flow
                                                - axes2_flow(row)};
                                            const auto val2{matrix.coeff(row, row - 1ll)};
                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: lower diagonal.");
                                            
                                        }
                                        { // main diagonal
                                            const auto val1{
                                                // account for the Laplace terms
                                                matrix_lap.coeff(row, row)
                                                // account for the flow
                                                + axes2_flow(row)
                                                // account for the capacity term
                                                + capacity(m_id, row)
                                            };
                                            const auto val2{matrix.coeff(row, row)};
                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: main diagonal.");
                                        }
                                        if (row < matrix.rows() - 1ll)
                                        {
                                            const auto val1{
                                                // account for the Laplace term
                                                matrix_lap.coeff(row, row + 1ll)};
                                            const auto val2{matrix.coeff(row, row + 1ll)};

                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: upper diagonal.");
                                        }
                                    }
                                }
                            }

                             {
                                const auto &splitY{solver->splitY_matrix};
                                const auto &splitY_lap{solver->splitY.LaplaceTerms()};
                                for (auto m_id{0ull}; m_id < splitY.size(); ++m_id)
                                {
                                    const auto &matrix = splitY[m_id];
                                    const auto &matrix_lap{splitY_lap[m_id]};
                                    const auto &axes1_flow{solver->convection_factory.get_flow_in_axes1().col(m_id).eval()};

                                    for (auto row{0ll}; row < matrix.rows(); ++row)
                                    {
                                        if (row > 0ll)
                                        {
                                            const auto flow{axes1_flow(row)};
                                            const auto val1{
                                                // account for the Laplace term
                                                matrix_lap.coeff(row, row - 1ll)
                                                // account for the flow
                                                - axes1_flow(row)};
                                            const auto val2{matrix.coeff(row, row - 1ll)};

                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: lower diagonal.");
                                        }
                                        { // main diagonal
                                            const auto val1{
                                                // account for the Laplace terms
                                                matrix_lap.coeff(row, row)
                                                // account for the flow
                                                + axes1_flow(row)
                                                // account for the capacity term
                                                + capacity(row, m_id)
                                            };
                                            const auto val2{matrix.coeff(row, row)};
                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: main diagonal.");
                                        }
                                        if (row < matrix.rows() - 1ll)
                                        {
                                            const auto val1{
                                                // account for the Laplace term
                                                matrix_lap.coeff(row, row + 1ll)};
                                            const auto val2{matrix.coeff(row, row + 1ll)};
                                            if(std::abs(val1 - val2) < tol*std::abs(val1 + val2))
                                                throw std::exception("Full Matrix coefficient is wrong: upper diagonal.");
                                        }
                                    }
                                }
                            }
                        }
                    }
                    solver->save_state();
                }
            }

            const History history;
            const cptr<Solver_t> solver;
        };
    } // EqSolver
} // GPN