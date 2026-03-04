#pragma once

#include <vector>
#include <algorithm>
#include <numeric>
#include <cassert>

#include <Eigen/Core>
#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>
#include <Injector/Grids/CoordinateTypes.h>

#include <Injector/Declarations.h>

namespace GPN
{
    namespace Grids
    {
        /// @brief Container for the dual grid stencils, i.e.
        /// nodes that must be included as grid nodes in dual grid,
        /// i.e., the cell boundaries.
        /// Physically, they are the boundaries of various layers.
        /// Further refinement is possible.
        struct GridDualStencils
        {
            GridDualStencils(
                const DualNodesContainer &adata) noexcept
                : GridDualStencils{
                      std::vector<RealType>(
                          adata.begin(),
                          adata.end())}
            {
            }

            GridDualStencils(
                const DualStepsContainer &adata) noexcept
                : GridDualStencils{partial_sum_steps(adata)}
            {
            }

            GridDualStencils(
                const std::vector<RealType> &nodes) noexcept
                : dual_nodes{copy_vals(nodes)}
            {
#pragma region ASSERTIONS
                // at least two nodes are required,
                // min and max boundares of computation domain
                // in that particular direction
                assert(nodes.size() > 1ull);
                // stencils must be strictly monotonuos
                for (size_t idx{0}; idx < nodes.size() - 1; ++idx)
                    assert(nodes[idx] < nodes[idx + 1]);
#pragma endregion
            }

            GridDualStencils(GridDualStencils &&) noexcept = default;
            GridDualStencils(const GridDualStencils &) noexcept = default;
            GridDualStencils() = delete;

            const auto &get_dual_nodes() const
            {
                return dual_nodes;
            }

            auto operator()(auto idx) const
            {
                assert(static_cast<ptrdiff_t>(idx) < static_cast<ptrdiff_t>(dual_nodes.size()));
                return dual_nodes(idx);
            }

            auto size() const
            {
                return dual_nodes.size();
            }

        public:
            // read-only
            const DualNodesContainer dual_nodes;

        private:
            static std::vector<RealType> partial_sum_steps(const DualStepsContainer &adata)
            {
                std::vector<RealType> out(adata.size() + 1ull, (RealType)0.0);

                std::partial_sum(
                    adata.cbegin(),
                    adata.cend(),
                    out.begin() + 1ull,
                    std::plus<RealType>{});
                return out;
            }
            static DualNodesContainer copy_vals(const std::vector<RealType> &nodes)
            {
                DualNodesContainer out(nodes.size());
                for (size_t idx{0ull}; idx < nodes.size(); ++idx)
                    out(idx) = nodes[idx];

                return out;
            }
        };

        /// @brief Container for dual grid nodes (refined as well as stencils).
        /// The nodes are somehow distributed,
        /// uniformly or non-uniformly, between adjuscent stencils.
        struct GridDual
        {
        public:
            /// @brief Simple ctor without mesh refinement.
            /// Only stencil nodes are used,
            /// without mesh refinement
            /// @param nodes stencils of dual mesh
            template <typename CoordinateType>
            GridDual(const GridDualStencils &nodes, const CoordinateType &ct) noexcept
                : GridDual{
                      nodes,                      // stencils for the dual mesh
                      nodes.get_dual_nodes(), ct} // nodes of the dual mesh --- same as stencils
            {
            }

            /// @brief Ctor with mesh refinement
            /// @tparam RefinementPolicy Type of mesh refinement policy
            /// @param nodes
            /// @param policy
            template <typename RefinementPolicy, typename CoordinateType>
            GridDual(
                RefinementPolicy &&policy,
                const GridDualStencils &dual_nodes_stencils,
                const CoordinateType &ct) noexcept
                : GridDual{
                      dual_nodes_stencils,                // nodes of dual mesh
                      policy.refine(dual_nodes_stencils), // nodes of dual mesh --- refined from stencils
                      ct}
            {
            }

            auto dual_size() const { return dual_nodes.size(); }
            auto mesh_size() const { return mesh_nodes.size(); }

            auto dual_coordinate(auto id) const
            {
                assert(id < dual_nodes.size());
                return dual_nodes(id);
            }

            GridDual(GridDual &&) noexcept = default;
            GridDual(const GridDual &) noexcept = default;
            GridDual() = delete;

            const auto &get_dual_nodes() const
            {
                return dual_nodes;
            }
            const auto &get_dual_steps() const
            {
                return dual_steps;
            }
            const auto &get_mesh_nodes() const
            {
                return mesh_nodes;
            }

            auto coordinate(auto id) const
            {
                assert(id < mesh_nodes.size());
                return mesh_nodes(id);
            }

            auto mesh_front() const
            {
                return mesh_nodes(0);
            }
            auto mesh_back() const
            {
                using namespace Eigen::placeholders;
                return mesh_nodes(last);
            }
            auto dual_front() const
            {
                return dual_nodes(0);
            }
            auto dual_back() const
            {
                using namespace Eigen::placeholders;
                return dual_nodes(last);
            }

        public:
            // Stencils of the dual mesh.
            // Here, jumps of physical properties occur.
            // These nodes must be included in the dual_nodes
            // container. So, that operator==() returns true.
            const GridDualStencils dual_stencils;
            // Dual mesh to be used in simulation
            const DualNodesContainer dual_nodes;
            // centers of control volumes
            const MeshNodesContainer mesh_nodes;
            // steps between dual nodes
            const DualStepsContainer dual_steps;

        protected:
            template <typename CoordinateType>
            GridDual(
                const GridDualStencils &nodes,
                const DualNodesContainer &refined_mesh,
                const CoordinateType &ct) noexcept
                : dual_stencils{nodes},
                  dual_nodes{refined_mesh},
                  // make mesh nodes -- centers of control volumes
                  mesh_nodes{CoordinateType::cell_centers(refined_mesh)},
                  dual_steps{CoordinateType::dual_steps(refined_mesh)}
            {
                assert(dual_stencils.size() <= dual_nodes.size());
                auto size{dual_nodes.size()};
                // nodes must be strictly monotonuos
                for (auto idx{size - size}; idx < dual_nodes.size() - 1; ++idx)
                    assert(dual_nodes[idx] < dual_nodes[idx + 1]);
            }
        };

        /// @brief Aggregates grid nodes and
        /// its associated properties, i.e.,
        /// volume per node, heat resistivity etc.
        /// @tparam CoordinateType_t Type of coordinate
        template <typename CoordinateType_t>
        //            requires CoordinateTypes::ICoordinate<CoordinateType_t>
        struct AxesGrid : public GridDual
        {
            using Axes = CoordinateType_t;

        public:
            AxesGrid(const GridDual &dual_nodes) noexcept
                : GridDual{dual_nodes},
                  control_volumes{CoordinateType_t::control_volumes(dual_nodes.dual_nodes)}, // make volumes of control cells
                  mesh_steps{CoordinateType_t::mesh_steps(dual_nodes.dual_nodes, Axes{})}
            {
                assert(dual_nodes.dual_size() > (decltype(dual_nodes.dual_size()))1ull);
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(dual_steps.size() + 1ull));
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(control_volumes.size() + 1ull));
                assert(dual_nodes.dual_size() == (decltype(dual_nodes.dual_size()))(mesh_nodes.size() + 1ull));
                assert(mesh_nodes.size() == (decltype(mesh_nodes.size()))(mesh_steps.size() + 1ull));
            }

            AxesGrid(AxesGrid &&) noexcept = default;
            AxesGrid(const AxesGrid &) noexcept = default;
            AxesGrid() = delete;

            // step between nodes id and id+1
            auto step(auto id) const
            {
                assert(id < mesh_steps.size());
                return mesh_steps(id);
            }

            auto volume(auto idx) const
            {
                assert(idx < control_volumes.size());
                return control_volumes(idx);
            }

            const auto &volumes() const
            {
                return control_volumes;
            }

            auto size() const = delete;

            const ControlVolumesContainer control_volumes;

        public:
            // steps between centers of control volumes
            const MeshStepsContainer mesh_steps;
        };
    } // Grids
} // GPN
