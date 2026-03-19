#pragma once

#include <Injector/Grids/Defines.h>

namespace GPN
{
    namespace PointTD
    {
        struct TDProperty
        {
            TDProperty(const RealType val)
                : val{val}
            {
            }

            operator const RealType() const
            {
                return val;
            }

            // Overloaded assignment operator
            TDProperty &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }

            const RealType val;
        };

        struct T : public TDProperty
        {
            // Overloaded assignment operator
            T &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }
        };
        struct P : public TDProperty
        {
            // Overloaded assignment operator
            P &operator=(RealType b)
            {
                const_cast<RealType&>(val) = b; // Copy the data
                return *this;      // Return a reference to the current object
            }
        };

    } // PointTD
    
    namespace ColumnTD
    {
        struct TDProperty
        {
            //    template<typename Container2D_t>
            TDProperty(const auto &val)
                : val{val}
            {
            }
            TDProperty(const MeshNodesContainer &val)
                : val{val}
            {
            }

            TDProperty(MeshNodesContainer &&val)
                : val{std::move(val)}
            {
            }

            TDProperty(const TDProperty &) = default;
            TDProperty(TDProperty &&) = default;

            static TDProperty set_const(
                const RealType val, const ptrdiff_t rows)
            {
                MeshNodesContainer out(rows);
                out.fill(val);
                return TDProperty(std::move(out));
            }

            operator const MeshNodesContainer &() const
            {
                return val;
            }

            RealType operator()(auto row) const
            {
                return val(row);
            }

            const auto &operator()() const
            {
                return val;
            }

            const auto rows() const
            {
                return val.rows();
            }
            constexpr auto cols() const
            {
                return 1ll;
            }

        protected:
            const MeshNodesContainer val;
        };

        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    } // ColumnTD

    namespace FieldTD
    {
        struct TDProperty
        {
            //    template<typename Container2D_t>
            TDProperty(const auto &val)
                : val{val}
            {
            }
            TDProperty(const GridNodeValues2D &val)
                : val{val}
            {
            }

            TDProperty(GridNodeValues2D &&val)
                : val{std::move(val)}
            {
            }

            TDProperty(const TDProperty &) = default;
            TDProperty(TDProperty &&) = default;

            static TDProperty set_const(
                const RealType val, const ptrdiff_t row, const ptrdiff_t col)
            {
                GridNodeValues2D out(row, col);
                out.fill(val);
                return TDProperty(std::move(out));
            }

            operator const GridNodeValues2D &() const
            {
                return val;
            }

            RealType operator()(auto row, auto col) const
            {
                return val(row, col);
            }

            const auto rows() const
            {
                return val.rows();
            }
            const auto cols() const
            {
                return val.cols();
            }

        protected:
            const GridNodeValues2D val;
        };

        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    } // FieldTD

    namespace ConstTD
    {
        struct TDProperty
        {
            TDProperty(const RealType val)
                : val{val}
            {
            }

            operator RealType() const
            {
                return val;
            }

            const RealType operator()(auto, auto) const
            {
                return val;
            }

        protected:
            const RealType val;
        };

        struct T : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        struct P : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    }
} // GPN