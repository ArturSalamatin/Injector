#pragma once

#include <vector>
#include <tuple>
#include <cassert>
#include <limits>

#include <Eigen/Dense>
#include <Eigen/Core>
#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/Grids1D.hpp>
#include <Injector/Properties/PhysicalField.hpp>

#include <Injector/Solver/SplittingMethod/SplitX.hpp>
#include <Injector/Solver/SplittingMethod/SplitY.hpp>

namespace GPN
{
    namespace EqSolver
    {
        namespace SplittingMethod
        {
            struct TemporalTerm
            {
                template <typename Capacity_t, typename Grid_t>
                TemporalTerm(
                    const Capacity_t &factor,
                    const Grid_t &grid)
                    : capacity{grid.volumes() * factor.values()} // volumes are taken into account
                {
                    for (auto j{0ll}; j < this->capacity.cols(); ++j)
                        for (auto i{0ll}; i < this->capacity.rows(); ++i)
                        {
                            assert(!std::isinf(this->capacity(i, j)));
                            assert(!std::isnan(this->capacity(i, j)));
                        }
                }

                auto Divide(RealType tau) const
                {
                    assert(tau != 0.0);
                    return (static_cast<RealType>(1.0) / tau) * capacity;
                }

            protected:
                // multiplied by cell volume
                const Eigen::ArrayXX<RealType> capacity;
            };

            template <
                typename Grid_t,
                typename Capacity_t,
                typename ConvectionTermFactory_t,
                typename BC_t>
            struct Solver
            {
                using Map1D =
                    Eigen::Map<
                        Eigen::ArrayX<RealType>>;
                using cMap1D =
                    Eigen::Map<
                        const Eigen::ArrayX<RealType>>;

                using Stride_t = Eigen::InnerStride<Eigen::Dynamic>;

                using cMap1D_Stride =
                    Eigen::Map<
                        const Eigen::VectorX<RealType>,
                        Eigen::Unaligned,
                        Stride_t>;

                using Map1D_Stride =
                    Eigen::Map<
                        Eigen::VectorX<RealType>,
                        Eigen::Unaligned,
                        Stride_t>;

                using RHS_t = Eigen::VectorX<RealType>;

                template <
                    typename LaplaceFactor_t>
                Solver(
                    const LaplaceFactor_t &laplace_factor,
                    const cptr<Grid_t> grid,
                    const Capacity_t &time_factor,
                    ConvectionTermFactory_t &convection_factory,
                    const State::State2D &initial_state,
                    const BC_t &bc,
                    RealType initial_moment)
                    : splitX{laplace_factor, grid},
                      splitY{laplace_factor, grid},
                      time_factor{time_factor, *grid},
                      grid{grid},
                      convection_factory{convection_factory},
                      first_coord_size{grid->first_coord.mesh_size()},
                      second_coord_size{grid->second_coord.mesh_size()},
                      state{initial_state}, // init with initial condition
                      bc{bc},
                      states(),
                      time_moments(),
                      cur_time{initial_moment}
                {

                    splitX_matrix = VectSpMatrix(first_coord_size);
                    splitY_matrix = VectSpMatrix(second_coord_size);

                    time_moments.reserve(10ull);
                    states.reserve(10ull);
                    save_state();

                    print();
                    print_conductivity(laplace_factor);
                    print_volumes(*grid);
                    print_specific_capacity(time_factor);
                }

                void print_volumes(const auto& grid) const
                {
                    std::string fname{"output/"};
                    
                    {
                        std::ofstream f{fname + "volumes.csv"};
                        f << grid.volumes();
                        f.close();
                    }
                }
                
                void print_specific_capacity(const auto& capacity) const
                {
                    std::string fname{"output/"};
                    
                    {
                        std::ofstream f{fname + "capacity.csv"};
                        f << capacity.values();
                        f.close();
                    }
                }

                void print_conductivity(const auto& laplace_factor) const
                {
                    std::string fname{"output/"};
                    
                    {
                        std::ofstream f{fname + "laplace_x.csv"};
                        f << laplace_factor.face_vals_axes2;
                        f.close();
                    }
                    
                    {
                        std::ofstream f{fname + "laplace_y.csv"};
                        f << laplace_factor.face_vals_axes1;
                        f.close();
                    }
                    
                }

                VectSpMatrix splitX_matrix, splitY_matrix;

                void save_state()
                {
                    time_moments.push_back(cur_time);
                    states.emplace_back(state);
                }

                Solver(const Solver &) = default;
                Solver(Solver &&) noexcept = default;

                template <typename Factory_t>
                static auto set_from_factory(const Factory_t &factory)
                {
                    return Solver{
                        factory.grid, factory.capacity,
                        factory.laplace_factor,
                        factory.initial_state,
                        factory.bc, factory.initial_moment};
                }

                void advance(RealType tau)
                {
                    convection_factory.set_flow_field(cur_time, tau);
                    //    convection_factory.set_boundary_conditions(t0, t1);

                    // tau_factor multiplies Delta_u at different time moments,
                    // i.e., t and t+tau
                    Eigen::ArrayXX<RealType> tau_factor{
                        time_factor.Divide(tau / 2.0)};

                    // solve a set of 1D problems in y-direction, for various x-coords
                    bc.set_vals(time_moments.back() + tau / 4.0);
                    solve_split_y(tau_factor.data());

                    // solve a set of 1D problems in x-direction, for various y-coords
                    bc.set_vals(time_moments.back() + tau / 2.0);
                    solve_split_x(tau_factor.data());

                    // solve a set of 1D problems in x-direction, for various y-coords
                    bc.set_vals(time_moments.back() + tau * 3.0 / 4.0);
                    solve_split_x(tau_factor.data());

                    // solve a set of 1D problems in y-direction, for various x-coords
                    bc.set_vals(time_moments.back() + tau);
                    solve_split_y(tau_factor.data());

                    cur_time += tau;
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

                template <typename Stream>
                void print_3diag_matrix(Stream &o, const auto &matrix) const
                {
                    ptrdiff_t size = matrix.rows();
                    Eigen::MatrixX<RealType> three_diag(3ll, size);
                    {
                        three_diag(0ll, 0ll) = std::numeric_limits<RealType>::quiet_NaN();
                        for (auto col{0ll}; col < size - 1ll; ++col)
                            three_diag(0ll, col + 1ll) = matrix.coeff(col, col + 1ll);
                    }
                    three_diag.row(1ll) = matrix.diagonal();
                    {
                        for (auto col{0ll}; col < size - 1ll; ++col)
                            three_diag(2ll, col) = matrix.coeff(col + 1ll, col);
                        three_diag(2ll, size - 1ll) = std::numeric_limits<RealType>::quiet_NaN();
                    }

                    const auto sep{";"};
                    const Eigen::IOFormat commaFmt(Eigen::StreamPrecision, 0, sep, sep, "\n", "", "", "");
                    o << three_diag.format(commaFmt);
                }

                template <typename Stream, typename Matrix_t>
                void print_3diag_matrix_set(Stream &o, const std::vector<Matrix_t> &matrix_c) const
                {
                    for (const auto &matrix : matrix_c)
                    {
                        print_3diag_matrix(o, matrix);
                        o << "\n\n";
                    }
                }

                void print_Laplace(const std::string &fname) const
                {
                    {
                        std::ofstream f{fname + "laplace_split_x.csv"};
                        print_3diag_matrix_set(f, splitX.LaplaceTerms());
                        f.close();
                    }
                    {
                        std::ofstream f{fname + "laplace_split_y.csv"};
                        print_3diag_matrix_set(f, splitY.LaplaceTerms());
                        f.close();
                    }
                }

                void print() const
                {
                    print_Laplace("output/");
                }

            protected:
                void solve_split_x(const RealType *const tau_factor)
                {
                    // nmbr of nodes in the 1D problem
                    ptrdiff_t chunk_size = second_coord_size;
                    // stride in a 1D layout of 2D unknown temperature values
                    ptrdiff_t stride_size = first_coord_size;
                    // to be provided to Eigen::Map
                    Stride_t stride{stride_size};

                    const auto &split_flow_field{
                        convection_factory.get_flow_in_axes2()};

#pragma omp parallel for // num_threads(16) schedule(dynamic)
                    //   take every line along x-direction. A line per y-node
                    //  It is a row of 2D grid representation
                    for (std::ptrdiff_t i = 0; i < first_coord_size; ++i)
                    {
                        // memory chunk in capacity-container, corresponding to x-line
                        const auto time_factor =
                            cMap1D_Stride{
                                tau_factor + i,
                                chunk_size, stride};

                        // memory chunk in temperature, corresponding to x-line
                        auto data =
                            Map1D_Stride{
                                state.cur_state.data() + i,
                                chunk_size, stride};

                        // right handside of Au = b problem
                        // source is only assumed in the last split step
                        RHS_t rhs{
                            (data.array() * time_factor.array()).matrix()};

                        // Laplace term
                        SpMatrix A{splitX.LaplaceTerm(i)};
                        // cumulative term
                        A.diagonal() = A.diagonal() + time_factor;
                        // convection term
                        const auto &flow{split_flow_field.row(i).head(second_coord_size).matrix().transpose()};
                        // exclude rightmost edge
                        A.diagonal() = A.diagonal() + flow;
                        // exclude leftmost and rightmost edges
                        for (auto idx{1ll}; idx < A.rows(); ++idx)
                            A.coeffRef(idx, idx - 1ll) -= flow(idx - 0ll);

                        // BC
                        applyBC_split_x(A, rhs, i);
                        // update current state
                        data = solve_linear_problem(A, rhs);

                        splitX_matrix[i] = A;
                    }
                }

                void solve_split_y(const RealType *const tau_factor)
                {
                    const auto &split_flow_field{
                        convection_factory.get_flow_in_axes1()};

#pragma omp parallel for
                    // take every line along x-direction. A line per y-node.
                    // It is a col of 2D grid representation
                    for (std::ptrdiff_t j = 0; j < second_coord_size; ++j)
                    {
                        // memory chunk in capacity-container, corresponding to x-line
                        const auto time_factor =
                            cMap1D{
                                tau_factor + first_coord_size * j,
                                first_coord_size};

                        // memory chunk in temperature, corresponding to x-line
                        auto data =
                            Map1D{
                                state.cur_state.data() + first_coord_size * j,
                                first_coord_size};

                        const auto source = 0.0;
                        // cMap1D{
                        //     properties->source_vol_f.data() + first_coord_size * j,
                        //     first_coord_size};

                        // right handside of Au = b problem
                        RHS_t rhs{(data * time_factor + source).matrix()};

                        // Laplace term
                        SpMatrix A{splitY.LaplaceTerm(j)};
                        // cumulative term
                        A.diagonal() = A.diagonal() + time_factor.matrix();
                        // convection term
                        const auto &temp_flow{split_flow_field.col(j).matrix()};
                        // negative flow values
                        const auto flow_plus{(temp_flow.array() + temp_flow.array().abs()) / 2.0};
                        assert(flow_plus.rows() == first_coord_size + 1ll);
                        assert(std::any_of(flow_plus.cbegin(), flow_plus.cend(), [](const RealType v)
                                           { return v >= 0.0; }));
                        // positive flow values
                        const auto flow_minus{(temp_flow.array() - temp_flow.array().abs()) / 2.0};
                        assert(flow_minus.rows() == first_coord_size + 1ll);
                        assert(std::any_of(flow_minus.cbegin(), flow_minus.cend(), [](const RealType v)
                                           { return v <= 0.0; }));

                        const auto &flow{split_flow_field.col(j).head(first_coord_size).matrix()};
                        // exclude leftmost edge

                        A.diagonal() = A.diagonal() + flow_plus.matrix().head(first_coord_size) - flow_minus.matrix().tail(first_coord_size);
                        // exclude leftmost and rightmost edges
                        for (auto idx{1ll}; idx < A.rows(); ++idx)
                            A.coeffRef(idx, idx - 1ll) -= flow_plus(idx);
                        // exclude leftmost and rightmost edges
                        for (auto idx{0ll}; idx < A.rows() - 1ll; ++idx)
                            A.coeffRef(idx, idx + 1ll) += flow_minus(idx + 1ll);
                        // BC
                        applyBC_split_y(A, rhs, j);

                        splitY_matrix[j] = A;

                        // update current state
                        data = solve_linear_problem(A, rhs);
                    }
                }

            public:
                const SplitX splitX;
                const SplitY splitY;

            protected:
                BC_t bc;

            public:
                const TemporalTerm time_factor;

            protected:
                double cur_time;
                // by reference!
            public:
                ConvectionTermFactory_t &convection_factory;

            protected:
                // required to keep grid in memory ////
                const cptr<Grid_t> grid; //////////////
                ///////////////////////////////////////
                const std::ptrdiff_t first_coord_size;
                const std::ptrdiff_t second_coord_size;
                State::State2D state;
                std::vector<State::State2D> states;
                std::vector<RealType> time_moments;

            protected:
                Eigen::SparseLU<SpMatrix> lu;

                Eigen::VectorXd solve_linear_problem(
                    const SpMatrix &A,
                    const Eigen::VectorX<RealType> &b)
                {
                    // A.makeCompressed();
                    Eigen::SparseLU<SpMatrix> lu;
                    lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                    lu.factorize(A);
                    return lu.solve(b);
                }

                void applyBC_split_x(SpMatrix &A, RHS_t &b, ptrdiff_t i)
                {
                    {
                        BoundaryConditions::MatrixView view{A.row(0ll), b.row(0ll), 0ll, 1ll};
                        bc.set_west_val(view, i);
                    }
                    {
                        std::ptrdiff_t n = A.outerSize() - 1;
                        BoundaryConditions::MatrixView view{A.row(n), b.row(n), n, n - 1};
                        bc.set_east_val(view, i);
                    }
                }

                void applyBC_split_y(SpMatrix &A, RHS_t &b, ptrdiff_t j)
                {
                    {
                        BoundaryConditions::MatrixView view{A.row(0ll), b.row(0ll), 0ll, 1ll};
                        bc.set_south_val(view, j);
                    }
                    {
                        std::ptrdiff_t n = A.outerSize() - 1;
                        BoundaryConditions::MatrixView view{A.row(n), b.row(n), n, n - 1};
                        bc.set_north_val(view, j);
                    }
                }
            };
        } // SplittingMethod
    } // EqSolver
} // GPN