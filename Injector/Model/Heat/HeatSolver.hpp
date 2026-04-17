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
        namespace Heat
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

                NonlinearTemporalTerm(
                    Capacity_t &&factor)
                    : factor{std::move(factor)},
                      tau{0.0}
                {
                }

                void start_divide_by_time_step(const RealType dt)
                {
                    assert(dt > 0.0);
                    const_cast<RealType &>(tau) = dt;
                    // factor is move-constructed,
                    // so, keep this assignment in ctor body
                    const_cast<Field_t &>(init_capacity) =
                        this->factor.init_capacity();
                    const_cast<Field_t &>(init_guess_by_dt) = Divide(dt, init_capacity);
                }
                void iterative_divide_by_time_step([[maybe_unused]] const Field_t /*dt*/)
                {
                }

                const Field_t init_guess_by_dt;

            protected:
                const Field_t init_capacity;
                const Capacity_t factor;
                auto Divide(const RealType dt, const auto &field) const
                {
                    assert(dt > 0.0);
                    return (static_cast<RealType>(1.0) / dt) * field;
                }

                const RealType tau;
            };

            template <typename Laplace_t>
            struct NonlinearLaplaceTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                NonlinearLaplaceTerm(
                    Laplace_t &&factor)
                    : factor{std::move(factor)}
                {
                }

                void set_start([[maybe_unused]] const Field_t &guess_T)
                {
                    const_cast<Field_t &>(cur_guess_axes1) = factor.laplace_axes1(guess_T);
                    const_cast<Field_t &>(cur_guess_axes2) = factor.laplace_axes2(guess_T);

                    // assert(cur_guess_axes1.rows() == sz1);
                    // assert(cur_guess_axes1.cols() == sz2 + 1ll);

                    // assert(cur_guess_axes2.rows() == sz1);
                    // assert(cur_guess_axes2.cols() == sz2 + 1ll);
                }

                void set_cur_guess([[maybe_unused]] const Field_t & /*guess_T*/)
                {
                }

                const Laplace_t factor;
                const Field_t cur_guess_axes1;
                const Field_t cur_guess_axes2;
            };

            template <typename Convection_t>
            struct NonlinearConvectionTerm
            {
                using Field_t = Eigen::ArrayXX<RealType>;

                NonlinearConvectionTerm(
                    Convection_t &&factor)
                    : factor{std::move(factor)}
                {
                }
                void set_start([[maybe_unused]] const auto & /*guess_T*/)
                {
                    cur_guess_pos_axes1 = factor.convection_axes1.face_heat_flux_pos();
                    cur_guess_neg_axes1 = factor.convection_axes1.face_heat_flux_neg();
                    cur_guess_pos_axes2 = factor.convection_axes2.face_heat_flux_pos();
                    cur_guess_neg_axes2 = factor.convection_axes2.face_heat_flux_neg();
                }

                const Convection_t factor;
                Field_t cur_guess_pos_axes1;
                Field_t cur_guess_pos_axes2;
                Field_t cur_guess_neg_axes1;
                Field_t cur_guess_neg_axes2;
            };

            namespace FullImplicit
            {
                template <
                    typename Grid2D_t,
                    typename Capacity_t,
                    typename Laplace_t,
                    typename Convection_t,
                    typename BC_t,
                    typename JT_t>
                struct FullImplicitSolver : public GPN::EqSolver::BaseNonlinearSolver
                {
                    using Base = GPN::EqSolver::BaseNonlinearSolver;

                    using Base::A;
                    using Base::rhs;

                    /// @brief
                    /// @param time_factor
                    /// @param laplace_factor
                    /// @param convection_factor
                    /// @param grid
                    /// @param initial_state temperature field in the entire conputation domain, 0 <= r <= R_ext
                    /// @param bc boundary conditions fpr the temperature problem
                    /// @param current_moment time moment at the beginning of the current temporal integration step
                    FullImplicitSolver(
                        Capacity_t &&time_factor,
                        Laplace_t &&laplace_factor,
                        Convection_t &&convection_factor,
                        JT_t &&jt_factor,
                        const cptr<Grid2D_t> grid,
                        const auto &initial_state,
                        const BC_t &bc,
                        const RealType current_moment)
                        : Base{
                              initial_state,
                              grid->mesh_size(),
                              grid->first_coord().mesh_size(),
                              grid->second_coord().mesh_size(),
                              current_moment},
                          time_factor{std::move(time_factor)},
                          laplace_factor{std::move(laplace_factor)},
                          convection_factor{std::move(convection_factor)},
                          jt_factor{std::move(jt_factor)},
                          grid{grid},
                          bc{bc}
                    {
                        assert(A_size == grid->mesh_size());
                    }

                    auto iterate_once()
                    {
                        time_factor.iterative_divide_by_time_step(Base::guess);
                        laplace_factor.set_cur_guess(Base::guess);
                        convection_factor.set_start(Base::guess);

                        assemble_matrix();
                        assemble_RHS();
                        Base::applyBC(bc, grid);
                        return solve_linear_problem();
                    }

                    void advance(const RealType tau)
                    {
                        assert(tau > 0.0);
                        // set capacity value and its derivative
                        // for the current guess.
                        // divide capacity factors by dt
                        time_factor.start_divide_by_time_step(tau);
                        jt_factor.init(tau);
                        laplace_factor.set_start(Base::guess);
                        convection_factor.set_start(Base::guess);
                        // update nonlinear boundary conditions
                        bc.set_bc_type(cur_time, tau);
                        const auto tmp = iterate_once();
                        Base::overall_guess = tmp; // copy assignment: keeps data() pointer stable so guess Map stays valid

                        // save the last guess
                        Base::state.cur_state = Base::guess;
                        Base::cur_time += tau;
                    }

                    void assemble_matrix()
                    {
                        // vector for the sparse matrix coefficients
                        TripletContainer tripletList;
                        tripletList.reserve(5ll * A_size);

                        // using Eigen::placeholders;
                        const auto sz1{Base::first_coord_size - 1ll};
                        const auto sz2{Base::second_coord_size - 1ll};

                        const auto &tau_factor{time_factor.init_guess_by_dt};
                        const auto &D1{laplace_factor.cur_guess_axes1};
                        const auto &D2{laplace_factor.cur_guess_axes2};
                        assert(D1.rows() == sz1);
                        assert(D1.cols() == sz2 + 1ll);
                        assert(D2.rows() == sz1 + 1ll);
                        assert(D2.cols() == sz2);
                        const GridNodeValues2D neg_axes1{D1 - convection_factor.cur_guess_neg_axes1.middleRows(1ll, sz1)};
                        const GridNodeValues2D pos_axes1{D1 + convection_factor.cur_guess_pos_axes1.middleRows(1ll, sz1)};
                        const GridNodeValues2D neg_axes2{D2 - convection_factor.cur_guess_neg_axes2.middleCols(1ll, sz2)};
                        const GridNodeValues2D pos_axes2{D2 + convection_factor.cur_guess_pos_axes2.middleCols(1ll, sz2)};

                        auto main_diag_coeffs{tau_factor};
                        main_diag_coeffs.topRows(sz1) += neg_axes1;
                        main_diag_coeffs.bottomRows(sz1) += pos_axes1;
                        main_diag_coeffs.leftCols(sz2) += neg_axes2;
                        main_diag_coeffs.rightCols(sz2) += pos_axes2;
                        // boundary convection: south/north boundary fluxes
                        main_diag_coeffs.topRows(1) += convection_factor.cur_guess_pos_axes1.topRows(1);
                        main_diag_coeffs.bottomRows(1) -= convection_factor.cur_guess_neg_axes1.bottomRows(1);
                        // boundary convection: west/east boundary fluxes
                        main_diag_coeffs.leftCols(1) += convection_factor.cur_guess_pos_axes2.leftCols(1);
                        main_diag_coeffs.rightCols(1) -= convection_factor.cur_guess_neg_axes2.rightCols(1);

                        {
                            const auto row{0ll};
                            { // top-left cell
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                            }
                            { // internal cols of top row
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                            }
                            { // top-right cell
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                            }
                        }
                        {
                            for (auto row{1ll}; row < tau_factor.rows() - 1ll; ++row)
                            {
                                { // leftmost col, internal rows
                                    const auto col{0ll};
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                                { // internal cells
                                    for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                    {
                                        const ptrdiff_t l{grid->to_linear(row, col)};
                                        tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                        tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                        tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                        tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                        tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                    }
                                }
                                { // rightmost col, internal rows
                                    const auto col{tau_factor.cols() - 1ll};
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l + 1ll, -neg_axes1(row, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                }
                            }
                        }
                        {
                            const auto row{tau_factor.rows() - 1ll};
                            { // bottom-left cell
                                const auto col{0ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                            }
                            { // internal cols of bottom row
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                    tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                                    tripletList.emplace_back(l, l + first_coord_size, -neg_axes2(row, col));
                                }
                            }
                            { // bottom-right cell
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - 1ll, -pos_axes1(row - 1ll, col));
                                tripletList.emplace_back(l, l - first_coord_size, -pos_axes2(row, col - 1ll));
                            }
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
                        Base::A = Eigen::SparseMatrix<RealType>{
                            // ctor for matrix
                            Base::A_size,
                            Base::A_size};

                        // nmbr of nonzeros in A is less than 5 diagonals
                        // for pure diffusional equation
                        Base::A.reserve(Base::A_size * 5ll);

                        A.setFromTriplets(tripletList.begin(), tripletList.end());
                    }

                    void assemble_RHS()
                    {
                        Base::rhs = (time_factor.init_guess_by_dt.array() * Base::guess.array()
                                    + jt_factor.values().array())
                                        .reshaped()
                                        .matrix();

                        assert(std::all_of(
                            rhs.cbegin(),
                            rhs.cend(),
                            [](const auto &v)
                            {
                                return !std::isnan(v) && !std::isinf(v);
                            }));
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
                    // updated on every time step
                    NonlinearTemporalTerm<Capacity_t> time_factor;
                    NonlinearLaplaceTerm<Laplace_t> laplace_factor;
                    NonlinearConvectionTerm<Convection_t> convection_factor;
                    JT_t jt_factor;
                    // required to keep grid in memory ////
                    const cptr<Grid2D_t> grid; //////////////
                    ///////////////////////////////////////
                };
            } // FullImplicitSolver
        } // Heat
    } // EqSolver
} // GPN