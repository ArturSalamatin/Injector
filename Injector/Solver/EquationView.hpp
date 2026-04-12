#pragma once

#include <cassert>
#include <vector>

#include <Eigen/SparseCore>
#include <Eigen/SparseLU>

#include <Injector/Grids/Defines.h>
#include <Injector/Solver/State2D.hpp>

namespace GPN
{
    namespace EqSolver
    {
        // single sparse matrix
        using SpMatrix = Eigen::SparseMatrix<RealType>;
        using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;

        struct EmptyConvectionField
        {
        };

        struct EmptyJT
        {
            EmptyJT(const ptrdiff_t rows, const ptrdiff_t cols)
                : rows{rows}, cols{cols} {}
            void init([[maybe_unused]] const RealType tau) {}
            GridNodeValues2D values() const
            {
                return GridNodeValues2D::Zero(rows, cols);
            }
        private:
            ptrdiff_t rows, cols;
        };

        template <typename Coefs_t>
        struct EquationView
        {
            using Matrix_t = Eigen::SparseMatrix<RealType>; // Eigen::Block<Eigen::SparseMatrix<RealType>, 1, -1, false>;
            EquationView(Matrix_t &A,
                         RealType &rhs,
                         const ptrdiff_t diag_id,
                         const Coefs_t &neib_ids)
                : matrix{A}, rhs{rhs},
                  diag_id{diag_id},
                  neib_ids{neib_ids}
            {
                assert(matrix.cols() > 1ll);
                for (const auto id : neib_ids)
                {
                    assert(id >= 0ll);
                    assert(id < matrix.cols() * matrix.cols());
                }
            }

            Matrix_t &matrix;
            RealType &rhs;
            const ptrdiff_t diag_id;
            const Coefs_t &neib_ids;

            void set_type_I(const auto desc)
            {
                // set diagonal value = 1.0
                matrix.coeffRef(diag_id, diag_id) = desc.factor;
                // set non-diagonal values = 0.0
                for (const auto id : neib_ids)
                    matrix.coeffRef(diag_id, id) = 0.0;
                //  set rhs = val to satisfy: 1.0*T = val
                rhs = desc.value;
            }
            void add_rhs_type_II(const auto desc)
            {
                // add the given flux to the rhs,
                // if type_I BC was not applied
                // from the other face
                if (is_type_I() == false)
                {
                    rhs += desc.value;
                    // also take into account possible variation of BC for Jacobi matrix
                    matrix.coeffRef(diag_id, diag_id) += desc.factor;
                }
            }
            void set_type_III(const auto desc)
            {
                if (is_type_I() == false)
                {
                    rhs += desc.value * desc.factor;
                    matrix.coeffRef(diag_id, diag_id) += desc.factor;
                }
            }

        protected:
            bool is_type_I() const
            { // type I BC in the row, if main_diag == 1.0, and other cols == 0.0
                bool flag{matrix.coeffRef(diag_id, diag_id) == 1.0};
                for (const auto id : neib_ids)
                    flag = flag && (matrix.coeffRef(diag_id, id) == 0.0);
                return flag;
            }
        };

        /// @brief Preallocates memory for the solvers
        struct BaseSolverData
        {
            using RHS_t = Eigen::VectorX<RealType>;

            BaseSolverData(
                const GridNodeValues2D &guess,
                const std::ptrdiff_t A_size,
                const std::ptrdiff_t first_coord_size,
                const std::ptrdiff_t second_coord_size)
                : first_coord_size{first_coord_size},
                  second_coord_size{second_coord_size},
                  overall_guess(A_size), // takes into account the entire vector of unknowns
                  A_size{A_size},
                  field_size{first_coord_size * second_coord_size},
                  rhs(A_size)
            {
                assert(A_size >= field_size);
                overall_guess.head(field_size) = guess.reshaped().matrix();
                rhs.fill(0.0);
            }
            
            Eigen::SparseMatrix<RealType> A;
            RHS_t rhs;

        protected:
            /// @brief The problem includes unknowns for the T or P-field
            /// and in case of P-problem may include additional variables
            /// due to boundary conditions. The respective memory is
            /// is allocated in the overall_guess member
            Eigen::VectorXd overall_guess;
            const std::ptrdiff_t A_size;
            const std::ptrdiff_t field_size;
            const std::ptrdiff_t first_coord_size;
            const std::ptrdiff_t second_coord_size;
        };


        /// @brief 
        struct BaseNonlinearSolver : public BaseSolverData
        {
            using Base = BaseNonlinearSolver;
            using Map_t = Eigen::Map<GridNodeValues2D>;

            BaseNonlinearSolver(
                const GridNodeValues2D &guess,
                const std::ptrdiff_t A_size,
                const std::ptrdiff_t first_coord_size,
                const std::ptrdiff_t second_coord_size,
                const RealType current_moment)
                : BaseSolverData{guess, A_size, first_coord_size, second_coord_size},
                  states(), time_moments(),
                  state{State::State2D{guess}},
                  cur_time{current_moment},
                  guess{cMapGridNodeValues2D(this->overall_guess.data(), first_coord_size, second_coord_size)},
                  rhs_field{Map_t(this->rhs.data(), first_coord_size, second_coord_size)}
            {
                time_moments.reserve(10ull);
                states.reserve(10ull);
                save_state();
            }

            const Eigen::VectorX<RealType> solve_linear_problem() const
            {
                // A.makeCompressed();
                Eigen::SparseLU<SpMatrix> lu;
                lu.analyzePattern(A); // this is common for every matrix A. Can be optimized
                lu.factorize(A);
                if (lu.info() != Eigen::Success)
                {
                    throw std::runtime_error("LU decomposition failed!");
                }
                const Eigen::VectorX<RealType> out{lu.solve(rhs)};
                assert(std::all_of(
                    out.cbegin(),
                    out.cend(),
                    [](const auto &v)
                    {
                        return !std::isnan(v) && !std::isinf(v);
                    }));

                return out;
            }

            void save_state()
            {
                time_moments.push_back(cur_time);
                states.emplace_back(state);
            }
            const State::State2D &get_state() const
            {
                return state;
            }

            const cMapGridNodeValues2D guess;
            Map_t rhs_field;

        protected:
            double cur_time;

            State::State2D state;
            std::vector<State::State2D> states;
            std::vector<RealType> time_moments;

        protected:
            /// @brief Apply boundary conditions of the problem
            /// @param guess current guess for the searched-for field of unknowns
            void applyBC(const auto &bc, const auto grid)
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

    } // EqSolver
} // GPN
