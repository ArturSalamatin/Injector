#pragma once

#include <vector>
#include <array>
#include <tuple>
#include <cassert>
#include <type_traits>

#include <Eigen/Dense>
#include <Eigen/Core>
#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids1D.hpp>
#include <Injector/Solver/State2D.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    namespace EqSolver
    {
        /// @brief A factor that multiplies the time derivative numerical approximation.
        /// It takes into account the capacity factor in the differential equation,
        /// the capacity member of the class,
        /// as well as the cell volumes in the finite volume approximation.
        /// Later the user of the class calls the divide_by_time_step method to
        /// divide the factor by dt for the particular time step of integration.
        template <typename Capacity_t>
        struct NonlinearTemporalTerm
        {
            using Field_t = Eigen::ArrayXX<RealType>;

            template <typename Capacity_t>
            NonlinearTemporalTerm(
                Capacity_t &&factor)
                : factor{std::move(factor)}
            {
                // factor is move-constructed,
                // so, keep this assignment in ctor body
                const_cast<Field_t &>(init_capacity) =
                    factor.init_capacity();
            }

            auto Divide(const RealType dt, const auto &field) const
            {
                assert(dt > 0.0);
                return (static_cast<RealType>(1.0) / dt) * field;
            }

            void start_divide_by_time_step(const RealType dt)
            {
                const_cast<Field_t &>(init_guess_by_dt) = Divide(dt, init_capacity);
            }
            void iterative_divide_by_time_step(const RealType dt, const Field_t &guess_P)
            {
                const_cast<Field_t &>(cur_guess_by_dt) = Divide(dt, factor(guess_P));
                const_cast<Field_t &>(cur_D_guess_DP_by_dt) = Divide(dt, factor.D_DP(guess_P));
            }

            const Capacity_t factor;
            const Field_t init_capacity;
            const Field_t
                init_guess_by_dt,
                cur_guess_by_dt,
                cur_D_guess_DP_by_dt;
        };

        template <typename Laplace_t>
        struct NonlinearLaplaceTerm
        {
            using Field_t = Eigen::ArrayXX<RealType>;

            template <typename Laplace_t>
            NonlinearLaplaceTerm(
                Laplace_t &&factor)
                : factor{std::move(factor)}
            {
            }

            void set_cur_guess(const Field_t &guess_P)
            {
                const_cast<Field_t &>(cur_guess) = factor(guess_P);
                const_cast<Field_t &>(cur_D_guess_DP) = factor.D_DP(guess_P);
            }

            const Laplace_t factor;
            const Field_t cur_guess, cur_D_guess_DP;
        };
    } // EqSolver
} // GPN

namespace GPN
{
    namespace EqSolver
    {
        namespace IterativeSolvers
        {
            template <
                typename Grid2D_t,
                typename Capacity_t,
                typename Laplace_t,
                typename BC_t>
            struct SimpleIterationSolver : public GPN::EqSolver::BaseNonlinearSolver
            {
                using Base = GPN::EqSolver::BaseNonlinearSolver;

                using Base::A;
                using Base::rhs;

                /// @brief
                /// @param laplace_factor
                /// @param grid
                /// @param time_factor
                /// @param convection_factory
                /// @param initial_state pressure field outside the sandface, r_w <= r <= R_ext
                /// @param bc
                /// @param current_moment time moment at the beginning of the current temporal integration step
                SimpleIterationSolver(
                    Capacity_t &&time_factor,
                    Laplace_t &&laplace_factor,
                    const cptr<Grid2D_t> grid,
                    const auto &initial_state,
                    const auto &bc_factory,
                    const RealType current_moment)
                    : Base{
                          initial_state,
                          grid->mesh_size() + BC_t::added_unknowns(),
                          grid->first_coord().mesh_size(),
                          grid->second_coord().mesh_size(),
                          current_moment},
                      time_factor{std::move(time_factor)},
                      laplace_factor{std::move(laplace_factor)},
                      grid{grid},
                      bc{[&]()
                         {
                             if constexpr (BC_t::added_unknowns() > 0ll)
                             {
                                 auto bc_obj = bc_factory.boundary_condition_factory(
                                     Base::guess,
                                     Eigen::Map<Eigen::VectorX<RealType>>(
                                         this->overall_guess.data() + Base::field_size,
                                         BC_t::added_unknowns()));
                                 this->overall_guess.tail(BC_t::added_unknowns()) =
                                     bc_factory.initial_added_unknowns();
                                 return bc_obj;
                             }
                             else
                                 return bc_factory.boundary_condition_factory(Base::guess);
                         }()}
                {
                    assert(Base::A_size == grid->mesh_size() + BC_t::added_unknowns());
                }

                auto iterate_once()
                {
                    // set permeability*rho/mu value and its derivative
                    // for the current guess.
                    laplace_factor.set_cur_guess(Base::guess);

                    assemble_matrix();
                    assemble_RHS();
                    Base::applyBC(bc, grid);

                    return Base::solve_linear_problem();
                }

                void advance(const RealType tau)
                {
                    assert(tau > 0.0);
                    // set capacity value and its derivative
                    // for the current guess.
                    // divide capacity factors by dt
                    time_factor.start_divide_by_time_step(tau);

                    // iterate within a time step
                    bool is_converged{false};
                    const auto s_max{50ll};
                    ptrdiff_t s{0ll};
                    auto max_delta{0.0};
                    auto max_guess{0.0};
                    while ((is_converged == false) && (s < s_max))
                    {
                        // update nonlinear boundary conditions
                        bc.set_bc_type(cur_time, tau);
                        // 2D view
                        // set capacity value and its derivative
                        // for the current guess.
                        // divide capacity factors by dt
                        time_factor.iterative_divide_by_time_step(tau, Base::guess);
                        const auto delta{iterate_once()};
                        // accumulate guess by adding the delta
                        Base::overall_guess += delta;
                        // is converged?
                        max_delta = delta/*.head(Base::field_size)*/.array().abs().maxCoeff();
                        const GridNodeValues2D temp{Base::guess.colwise() - Base::guess.rightCols(1ll).col(0ll)};
                        // take diffs from external contour pressure as ref values
                        max_guess = (Base::guess.colwise() - Base::guess.rightCols(1ll).col(0ll)).abs().maxCoeff();
                        is_converged = (max_delta < 1e-9 * max_guess) || (max_delta < 1e-11);

                        ++s;
                    }

                    // Re-sync added unknowns (e.g. p_ref) with the converged pressure field,
                    // then re-assemble the matrix so get_problem_matrix() is consistent
                    // with p_bot() at query time.
                    if constexpr (BC_t::added_unknowns() > 0ll)
                    {
                        bc.set_bc_type(cur_time, tau);
                        bc.assemble_balance_row = true;
                        laplace_factor.set_cur_guess(Base::guess);
                        time_factor.iterative_divide_by_time_step(tau, Base::guess);
                        assemble_matrix();
                        assemble_RHS();
                        Base::applyBC(bc, grid);
                        bc.assemble_balance_row = false;
                    }

                    // save the last guess
                    state.cur_state = guess;
                    cur_time += tau;
                }

                void assemble_matrix()
                {
                    const auto &is_permeable{time_factor.factor.is_permeable()};
                    // total nmbr of cells outside the sandface
                    assert(A_size == grid->mesh_size() + BC_t::added_unknowns());

                    // vector for the sparse matrix coefficients
                    TripletContainer tripletList;
                    tripletList.reserve(6ll * A_size);

                    // tau_factor = DcapacityDp/tau multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    const auto &tau_factor{time_factor.cur_D_guess_DP_by_dt};
                    const auto &K{laplace_factor.cur_guess};
                    const auto &DKDP{laplace_factor.cur_D_guess_DP};
                    assert(A_size - BC_t::added_unknowns() == tau_factor.size());
                    assert(A_size - BC_t::added_unknowns() - first_coord_size == K.size());

                    const auto sz{second_coord_size - 1ll};
                    const auto temp{(((Base::guess.rightCols(sz) - Base::guess.leftCols(sz)) * DKDP) / 2.0).eval()};

                    auto main_diag_coeffs{tau_factor};
                    main_diag_coeffs.rightCols(sz) += K + temp;
                    main_diag_coeffs.leftCols(sz) += K - temp;

                    // put the capacity term into the tripletList
                    for (auto row{0ll}; row < tau_factor.rows(); ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
                            { // leftmost col
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (Base::guess(row, col) - Base::guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                            }
                            { // internal cols
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (Base::guess(row, col) - Base::guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                                    tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (Base::guess(row, col) - Base::guess(row, col - 1ll)) * DKDP(row, col - 1ll) / 2.0);
                                }
                            }
                            { // rightmost col
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (Base::guess(row, col) - Base::guess(row, col - 1ll)) * DKDP(row, col - 1ll) / 2.0);
                            }
                        }
                        else
                        {
                            for (auto col{0ll}; col < tau_factor.cols(); ++col)
                            {
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, 1.0);
                            }
                        }
                    }

                    if constexpr (BC_t::added_unknowns() > 0ll)
                    {
                        bc.set_triplet(tripletList);
                    }
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v.value()) && !std::isinf(v.value());
                        }));
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [this](const auto &v)
                        {
                            return (v.row() < this->A_size) && (v.row() >= 0ll);
                        }));
                    assert(std::all_of(
                        tripletList.cbegin(),
                        tripletList.cend(),
                        [this](const auto &v)
                        {
                            return (v.col() < this->A_size) && (v.col() >= 0ll);
                        }));

                    // assume that the total nmbr of unknows
                    // is just a scalar value per mesh cell.
                    // TODO: add unknows for the well BCs
                    A = Eigen::SparseMatrix<RealType>{
                        // ctor for matrix
                        A_size,
                        A_size};
                    // nmbr of nonzeros in A is less than 5 diagonals
                    // for pure diffusional equation
                    A.reserve(A_size * 5ll);

                    A.setFromTriplets(tripletList.begin(), tripletList.end());
                }

                void assemble_RHS()
                {
                    rhs.fill(0.0);
                    rhs_field = -(time_factor.cur_guess_by_dt - time_factor.init_guess_by_dt);

                    const auto &K{laplace_factor.cur_guess};

                    const auto sz{second_coord_size - 1ll};
                    // view as a single column
                    const GridNodeValues2D temp{
                        (Base::guess.leftCols(sz).array() * K.array() -
                         Base::guess.rightCols(sz).array() * K.array())};

                    rhs_field.leftCols(sz) -= temp;
                    rhs_field.rightCols(sz) -= -temp;

                    assert(std::all_of(
                        rhs.cbegin(),
                        rhs.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    const auto &is_permeable{time_factor.factor.is_permeable()};
                    for (auto row{0ll}; row < is_permeable.rows(); ++row)
                    {
                        if (is_permeable(row) == 0.0)
                        {
                            for (auto col{0ll}; col < second_coord_size; ++col)
                            {
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                rhs(l) = 0.0;
                            }
                        }
                    }

                    if constexpr (BC_t::added_unknowns() > 0ll)
                    {
                        bc.set_rhs(
                            Eigen::Map<Eigen::VectorX<RealType>>(
                                // pointer to the first variable added because of 
                                // boundary conditions
                                rhs.data()+field_size, 
                                // nmbr of new variables because of boundary conditions
                                BC_t::added_unknowns()));
                    }
                }

                struct Solution
                {
                    Solution(
                        const std::vector<RealType> &times,
                        const std::vector<State::State2D> &states)
                        : times{times}, states{states}
                    {
                    }

                    auto back() const
                    {
                        return std::pair{times.back(), states.back()};
                    }

                    const std::vector<RealType> &times;
                    const std::vector<State::State2D> &states;
                };

                Solution solution() const
                {
                    return {time_moments, states};
                }

            protected:
                BC_t bc;
                // updated on every guess
                NonlinearTemporalTerm<Capacity_t> time_factor;
                NonlinearLaplaceTerm<Laplace_t> laplace_factor;
                // required to keep grid in memory ////
                const cptr<Grid2D_t> grid; //////////////
                ///////////////////////////////////////
            };
        } // SplittingMethod
    } // EqSolver
} // GPN