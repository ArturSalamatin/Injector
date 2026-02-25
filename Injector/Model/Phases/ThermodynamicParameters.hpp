#pragma once

#include <Eigen/Dense>

#include <Injector/Grids/Defines.h>


namespace GPN
{
    namespace FieldTD
    {
        struct TDProperty 
        {
        //    template<typename Container2D_t>
            TDProperty(const auto& val)
            : val{val}
            {}
            TDProperty(const GridNodeValues2D& val)
            : val{val}
            {}
            
            TDProperty(GridNodeValues2D&& val)
            : val{std::move(val)}
            {}

            TDProperty(const TDProperty&) = default;
            TDProperty(TDProperty&&) = default;

            static TDProperty set_const(
                const RealType val, const ptrdiff_t row, const ptrdiff_t col) 
            {
                GridNodeValues2D out(row, col);
                out.fill(val);
                return TDProperty(std::move(out));
            }

            operator const GridNodeValues2D&() const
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

        struct Temperature : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        struct Pressure : public TDProperty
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
            {}

            operator RealType() const
            {
                return val;
            }
            
            const RealType operator()(auto , auto ) const
            {
                return val;
            }

            protected:
            const RealType val;
        };

        struct Temperature : public TDProperty
        {
            using TDProperty::TDProperty;
        };

        struct Pressure : public TDProperty
        {
            using TDProperty::TDProperty;
        };
    }
} // GPN