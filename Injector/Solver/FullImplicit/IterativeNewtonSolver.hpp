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

#include <Injector/Solver/CapacityTerm.hpp>
#include <Injector/Solver/SplittingMethod/SplitX.hpp>
#include <Injector/Solver/SplittingMethod/SplitY.hpp>
#include <Injector/Solver/EquationView.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace FullImplicit
        {
            template <
                typename Grid2D_t,
                typename Capacity_t,
                typename ConvectionTermFactory_t,
                typename BC_t>
            struct IterativeNewtonSolver
            {
                using SpMatrix = SplittingMethod::SpMatrix;
                using RHS_t = Eigen::VectorX<RealType>;

                /// @brief
                /// @tparam LaplaceFactor_t
                /// @param laplace_factor
                /// @param grid
                /// @param time_factor
                /// @param convection_factory
                /// @param initial_state pressure field outside the sandface, r_w <= r <= R_ext
                /// @param bc
                /// @param initial_moment
                template <
                    typename LaplaceFactor_t>
                IterativeNewtonSolver(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid2D_t> grid,
                    const Capacity_t &time_factor,
                    ptr<ConvectionTermFactory_t> convection_factory,
                    const State::State2D &initial_state,
                    const BC_t &bc,
                    const RealType initial_moment)
                    : splitX{laplace_factor, grid},
                      splitY{laplace_factor, grid},
                      time_factor{time_factor, *grid},
                      grid{grid},
                      convection_factory{convection_factory},
                      first_coord_size{grid->first_coord().mesh_size()},
                      second_coord_size{grid->second_coord().mesh_size()},
                      state{initial_state}, // init with initial condition
                      bc{bc},
                      states(),
                      tau{0.0},
                      time_moments(),
                      cur_time{initial_moment},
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

                void advance(const RealType tau)
                {
                    static_assert(std::is_same_v<ConvectionTermFactory_t, EmptyConvectionField> == true);
                    assert(tau > 0.0);

                    this->tau = tau;
                    // divide capacity temporal factor by dt
                    time_factor.divide_by_time_step(tau);
                    // update types of boundary conditions
                    bc.set_bc_type(cur_time + tau);

                    assemble_matrix();
                    assemble_RHS();

                    // BC
                    applyBC(A, rhs);

                    state.cur_state = solve_linear_problem(A, rhs);

                    cur_time += tau;
                }

                void assemble_matrix()
                {
                    // total nmbr of cells outside the sandface
                    assert(A_size == grid->mesh_size());

                    // vector for the sparse matrix coefficients
                    TripletContainer tripletList;
                    tripletList.reserve(6ll * A_size);

                    // assume that the total nmbr of unknows
                    // is just a scalav value per mesh cell.
                    // TODO: add unknows for the well BCs
                    A = Eigen::SparseMatrix<RealType>{
                        // ctor for matrix
                        A_size,
                        A_size};

                    // nmbr of nonzeros in A is less than 5 diagonals
                    // for pure diffusional equation
                    A.reserve(A_size * 5ll);

                    // tau_factor = capacity/tau multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    const auto &tau_factor{time_factor.capacity_by_dt};
                    assert(A_size == tau_factor.size());

                    // put the capacity term into the tripletList
                    for (auto row{0ll}; row < tau_factor.rows(); ++row)
                    {
                        for (auto col{0ll}; col < tau_factor.cols(); ++col)
                        {
                            const ptrdiff_t l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, tau_factor(row, col));
                        }
                    }

                    // put terms due to derivatives in x-direction
                    // for every y
                    assemble_y(tripletList);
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

                    A.setFromTriplets(tripletList.begin(), tripletList.end());
                }

                Eigen::SparseMatrix<RealType> A;
                RHS_t rhs;
                RealType tau;

                void assemble_RHS()
                {
                    rhs = (state.cur_state.array() * time_factor.capacity_by_dt.array())
                              .reshaped(A_size, 1ll)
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

                const State::State2D &get_state() const
                {
                    return state;
                }

            protected:
                void assemble_x(auto &tripletList)
                {
                    //  Take every line for a fixed x node.
                    //  It is a row of 2D grid representation
                    for (auto row{0ll}; row < first_coord_size; ++row)
                    {
                        // copy Laplace term in y-direction for a fixed x
                        const SpMatrix &A{splitX.LaplaceTerm(row)};

                        // upper diagonal
                        for (auto col{0ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l + first_coord_size,
                                                     A.coeff(col, col + 1ll));
                        }

                        // main diagonal
                        const auto diag{(A.diagonal()).eval()};
                        assert(diag.size() == second_coord_size);

                        for (auto col{0ll}; col < second_coord_size; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, diag(col));
                        }

                        // lower diagonal
                        for (auto col{1ll}; col < second_coord_size; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            assert(l >= first_coord_size);
                            tripletList.emplace_back(
                                l, l - first_coord_size,
                                A.coeff(col, col - 1ll));
                        }
                    }
                }

                void assemble_y(auto &tripletList)
                {
                    // take every line for a fixed y-node.
                    // It is a col of 2D grid representation
                    for (auto col{0ll}; col < second_coord_size; ++col)
                    {
                        // Laplace term
                        const SpMatrix &A{splitY.LaplaceTerm(col)};

                        // upper diagonal
                        for (auto row{0ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l + 1ll,
                                                     A.coeff(row, row + 1ll));
                        }

                        // main diagonal
                        const auto diag{(A.diagonal()).eval()};
                        assert(diag.size() == first_coord_size);
                        for (auto row{0ll}; row < first_coord_size; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            tripletList.emplace_back(l, l, diag(row));
                        }

                        // lower diagonal
                        for (auto row{1ll}; row < first_coord_size; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            assert(l >= 1ll);
                            tripletList.emplace_back(
                                l, l - 1ll,
                                A.coeff(row, row - 1ll));
                        }
                    }
                }

                const SplittingMethod::SplitX splitX;
                const SplittingMethod::SplitY splitY;
                const ptrdiff_t A_size;
                BC_t bc;
                // updated on every time step
                TemporalTerm time_factor;
                double cur_time;
                // by reference!
                ptr<ConvectionTermFactory_t> convection_factory;
                // required to keep grid in memory ////
                const cptr<Grid2D_t> grid; //////////////
                ///////////////////////////////////////
                const std::ptrdiff_t first_coord_size;
                const std::ptrdiff_t second_coord_size;
                State::State2D state;
                std::vector<State::State2D> states;
                std::vector<RealType> time_moments;

            protected:
                Eigen::SparseLU<SpMatrix> lu;

                State::State2D::State_Container solve_linear_problem(
                    const SpMatrix &A,
                    const Eigen::VectorX<RealType> &b)
                {
                    // A.makeCompressed();
                    Eigen::SparseLU<SpMatrix> lu;
                    lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                    lu.factorize(A);
                    if (lu.info() != Eigen::Success)
                    {
                        throw std::runtime_error("LU decomposition failed!");
                    }
                    const Eigen::VectorXd out{lu.solve(b)};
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
                void applyBC(SpMatrix &A, Eigen::VectorX<RealType> &b)
                {
                    { // west face
                        const auto col{0ll};
                        {
                            auto row{0ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_west_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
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
                                A, b(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        for (auto row{1ll}; row < first_coord_size - 1ll; ++row)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 3ull>{l - 1, l + 1, l - first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neibs};
                            bc.set_east_val(view, row);
                        }
                        {
                            auto row{first_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neibs{std::array<ptrdiff_t, 2ull>{l - 1, l - first_coord_size}};
                            EquationView view{
                                A, b(l),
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
                                A, b(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l + 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_south_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 2ll>{l - first_coord_size, l + 1}};

                            EquationView view{
                                A, b(l),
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
                                A, b(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        for (auto col{1ll}; col < second_coord_size - 1ll; ++col)
                        {
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1, l + first_coord_size}};
                            EquationView view{
                                A, b(l),
                                l,
                                neib};
                            bc.set_north_val(view, col);
                        }
                        {
                            const auto col{second_coord_size - 1ll};
                            const auto l{grid->to_linear(row, col)};
                            const auto neib{std::array<ptrdiff_t, 3ll>{l - first_coord_size, l - 1}};
                            EquationView view{
                                A, b(l),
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