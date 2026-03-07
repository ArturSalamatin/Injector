#pragma once

#include <vector>
#include <array>
#include <tuple>
#include <cassert>
#include <type_traits>
#include <iostream>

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
            struct SimpleIterationSolver
            {
                using RHS_t = Eigen::VectorX<RealType>;

                Eigen::SparseMatrix<RealType> A;
                RHS_t rhs;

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
                    const BC_t &bc,
                    const RealType current_moment)
                    : time_factor{std::move(time_factor)},
                      laplace_factor{std::move(laplace_factor)},
                      grid{grid},
                      first_coord_size{grid->first_coord().mesh_size()},
                      second_coord_size{grid->second_coord().mesh_size()},
                      state{State::State2D{initial_state}}, // init with initial condition
                      bc{bc},
                      states(),
                      time_moments(),
                      cur_time{current_moment},
                      A_size{grid->mesh_size()}
                {
                    time_moments.reserve(10ull);
                    states.reserve(10ull);
                    save_state();
                }

                void save_state()
                {
                    time_moments.push_back(cur_time);
                    states.emplace_back(state);
                }

                auto iterate_once(const auto &guess)
                {
                    // set permeability*rho/mu value and its derivative
                    // for the current guess.
                    laplace_factor.set_cur_guess(guess);

                    assemble_matrix();
                    assemble_RHS(guess);
                    applyBC();

                    rhs -= A * guess.reshaped(A_size, 1ll).matrix();

                    return solve_linear_problem();
                }

                void advance(const RealType tau)
                {
                    assert(tau > 0.0);
                    // set capacity value and its derivative
                    // for the current guess.
                    // divide capacity factors by dt
                    time_factor.start_divide_by_time_step(tau);
                    // update types of boundary conditions
                    bc.set_bc_type(cur_time + tau);

                    // 2D view
                    auto guess{state.cur_state};

                    // iterate within a time step
                    bool is_converged{false};
                    ptrdiff_t s{0ll};
                    while ((is_converged == false) && (s < 5))
                    { // 2D view
                        // set capacity value and its derivative
                        // for the current guess.
                        // divide capacity factors by dt
                        time_factor.iterative_divide_by_time_step(tau, guess);
                        const auto delta{iterate_once(guess)};
                        // accumulate guess by adding the delta
                        guess += delta;
                        // is converged?
                        is_converged = delta.abs().maxCoeff() < 1e-10;
                        ++s;

                        std::cout << "s: " << s << ", max_delta: " << delta.abs().maxCoeff() << std::endl;
                    }

                    // save the last guess
                    state.cur_state = guess;

                    cur_time += tau;
                }

                void assemble_matrix()
                {
                    const auto &is_permeable{time_factor.factor.is_permeable};
                    // total nmbr of cells outside the sandface
                    assert(A_size == grid->mesh_size());

                    // vector for the sparse matrix coefficients
                    TripletContainer tripletList;
                    tripletList.reserve(6ll * A_size);

                    // tau_factor = DcapacityDp/tau multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    const auto &tau_factor{time_factor.cur_D_guess_DP_by_dt};
                    const auto &K{laplace_factor.cur_guess};
                    const auto &DKDP{laplace_factor.cur_D_guess_DP};
                    const auto temp{(((guess.rightCols(sz) - guess.leftCols(sz)) * DKDP) / 2.0).eval()};
                    assert(A_size == tau_factor.size());
                    assert(A_size - first_coord_size == K.size());

                    const auto sz{second_coord_size - 1ll};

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
                                tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (guess(row, col) - guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                            }
                            { // internal cols
                                for (auto col{1ll}; col < tau_factor.cols() - 1ll; ++col)
                                {
                                    const ptrdiff_t l{grid->to_linear(row, col)};
                                    tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                    tripletList.emplace_back(l, l + first_coord_size, -K(row, col) + (guess(row, col) - guess(row, col + 1ll)) * DKDP(row, col) / 2.0);
                                    tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (guess(row, col) - guess(row, col - 1ll)) * DKDP(row, col - 11) / 2.0);
                                }
                            }
                            { // rightmost col
                                const auto col{tau_factor.cols() - 1ll};
                                const ptrdiff_t l{grid->to_linear(row, col)};
                                tripletList.emplace_back(l, l, main_diag_coeffs(row, col));
                                tripletList.emplace_back(l, l - first_coord_size, -K(row, col - 1ll) + (guess(row, col) - guess(row, col - 1ll)) * DKDP(row, col - 11) / 2.0);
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

                    std::cout << "tau_factor:\n"
                              << tau_factor << std::endl;

                    // put terms due to derivatives in x-direction
                    // for every y
                    // assemble_y(tripletList);
                    // put terms due to derivatives in y-direction
                    // for every x
                    assemble_x(tripletList);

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

                    std::cout << "A:\n"
                              << Eigen::MatrixXd{A} << std::endl;
                }

                void assemble_RHS(const auto &guess)
                {
                    rhs = -(time_factor.cur_guess_by_dt.array() - time_factor.init_guess_by_dt.array())
                               .reshaped(A_size, 1ll)
                               .matrix();

                    const auto &K{laplace_factor.cur_guess};

                    // view as a single column
                    const RHS_t temp{
                        (guess.leftCols(second_coord_size - 1ll).array() * K.array() -
                         guess.rightCols(second_coord_size - 1ll).array() * K.array())
                            .reshaped()
                            .matrix()};

                    rhs.head(first_coord_size * (second_coord_size - 1ll)) -=
                        temp;
                    rhs.tail(first_coord_size * (second_coord_size - 1ll)) -=
                        -temp;

                    assert(std::all_of(
                        rhs.cbegin(),
                        rhs.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    const auto &is_permeable{time_factor.factor.is_permeable};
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

                const State::State2D &get_state() const
                {
                    return state;
                }

            protected:
                void assemble_x(auto &tripletList)
                {
                    const auto &is_permeable{time_factor.factor.is_permeable};
                    //  Take every line for a fixed x node.
                    //  It is a row of 2D grid representation
                    for (auto row{0ll}; row < first_coord_size; ++row)
                    {
                        if (is_permeable(row) == 1.0)
                        {
                            // // copy Laplace term in y-direction for a fixed x
                            // const SpMatrix &A{splitX.LaplaceTerm(row)};

                            // // upper diagonal
                            // for (auto col{0ll}; col < second_coord_size - 1ll; ++col)
                            // {
                            //     const auto l{grid->to_linear(row, col)};
                            //     tripletList.emplace_back(l, l + first_coord_size,
                            //                              A.coeff(col, col + 1ll));
                            // }

                            // // main diagonal
                            // const auto diag{(A.diagonal()).eval()};
                            // assert(diag.size() == second_coord_size);

                            // for (auto col{0ll}; col < second_coord_size; ++col)
                            // {
                            //     const auto l{grid->to_linear(row, col)};
                            //     tripletList.emplace_back(l, l, diag(col));
                            // }

                            // // lower diagonal
                            // for (auto col{1ll}; col < second_coord_size; ++col)
                            // {
                            //     const auto l{grid->to_linear(row, col)};
                            //     assert(l >= first_coord_size);
                            //     tripletList.emplace_back(
                            //         l, l - first_coord_size,
                            //         A.coeff(col, col - 1ll));
                            // }
                        }
                        else
                        {
                        }
                    }
                }

                // void assemble_y(auto &tripletList)
                // {
                //     // take every line for a fixed y-node.
                //     // It is a col of 2D grid representation
                //     for (auto col{0ll}; col < second_coord_size; ++col)
                //     {
                //         // Laplace term
                //         const SpMatrix &A{splitY.LaplaceTerm(col)};

                //         // upper diagonal
                //         for (auto row{0ll}; row < first_coord_size - 1ll; ++row)
                //         {
                //             const auto l{grid->to_linear(row, col)};
                //             tripletList.emplace_back(l, l + 1ll,
                //                                      A.coeff(row, row + 1ll));
                //         }

                //         // main diagonal
                //         const auto diag{(A.diagonal()).eval()};
                //         assert(diag.size() == first_coord_size);
                //         for (auto row{0ll}; row < first_coord_size; ++row)
                //         {
                //             const auto l{grid->to_linear(row, col)};
                //             tripletList.emplace_back(l, l, diag(row));
                //         }

                //         // lower diagonal
                //         for (auto row{1ll}; row < first_coord_size; ++row)
                //         {
                //             const auto l{grid->to_linear(row, col)};
                //             assert(l >= 1ll);
                //             tripletList.emplace_back(
                //                 l, l - 1ll,
                //                 A.coeff(row, row - 1ll));
                //         }
                //     }
                // }

                const ptrdiff_t A_size;
                BC_t bc;
                // updated on every time step
                NonlinearTemporalTerm<Capacity_t> time_factor;
                NonlinearLaplaceTerm<Laplace_t> laplace_factor;
                double cur_time;
                // required to keep grid in memory ////
                const cptr<Grid2D_t> grid; //////////////
                ///////////////////////////////////////
                const std::ptrdiff_t first_coord_size;
                const std::ptrdiff_t second_coord_size;
                State::State2D state;
                std::vector<State::State2D> states;
                std::vector<RealType> time_moments;

            protected:
                State::State2D::State_Container solve_linear_problem() const
                {
                    // A.makeCompressed();
                    Eigen::SparseLU<SpMatrix> lu;
                    lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                    lu.factorize(A);
                    if (lu.info() != Eigen::Success)
                    {
                        throw std::runtime_error("LU decomposition failed!");
                    }
                    const Eigen::VectorXd out{lu.solve(rhs)};
                    assert(std::all_of(
                        out.cbegin(),
                        out.cend(),
                        [](const auto &v)
                        {
                            return !std::isnan(v) && !std::isinf(v);
                        }));

                    return out.array().reshaped(first_coord_size, second_coord_size);
                }

                /// @brief Apply boundary conditions of the problem
                /// @param A NxN sparse matrix of the problem with a row per every node of the 2D mesh
                /// @param b Nx1 vector of the rhs of the algebraic problem
                void applyBC()
                {
                    { // west face
                        const auto col{0ll};
                        {
                            auto row{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                    }
                    { // east face
                        const auto col{second_coord_size - 1ll};
                        {
                            auto row{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l - first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l - first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l - first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                    }

                    { // south face
                        const auto row{0ll};
                        {
                            const auto col{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l + 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l - first_coord_size, l + 1}};

                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                    }
                    { // north face
                        const auto row{first_coord_size - 1ll};
                        {
                            const auto col{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l - 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1, l + first_coord_size}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1}};
                            EquationView view{
                                A, rhs(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                    }
                }
            };
        } // SplittingMethod
    } // EqSolver
} // GPN