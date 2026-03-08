#pragma once

#include <vector>
#include <array>

#ifdef MYLIBRARY_EXPORT
#define LIBRARY_API __declspec(dllexport)
#else
#define LIBRARY_API __declspec(dllimport)
#endif

#include <vector>
#include <GasProducer/Defines.h>
#include <nlohmann/json.hpp>

using VR = std::vector<RealType>;
using json = nlohmann::json;

class CustomVector;
#pragma warning(push)
#pragma warning(disable : 4251)

namespace GasProducer
{
    class LIBRARY_API Wrapper
    {
        // {density, specific_heat_capacity, het_conductivity, thickness, inner_radius, depth}
        using MaterialProps = std::array<RealType, 6>;

    public:
        Wrapper(const json &data);

        // Wrapper(
        //     // fluid params in SI
        //     const RealType density,                 // kg/(m^3)
        //     const RealType capacity,                // J/(kg*K) /* specific heat capacity */
        //     const RealType viscosity,               // Pa*s
        //     const RealType heat_conductivity_fluid, // W/(m*K)
        //     const RealType joule_thomson,           // K/bar
        //     // grid
        //     const RealType rMin,         // m /* typically would be zero */
        //     const RealType rMax,         // m
        //     const RealType q,            // --, q >= 1.0 /* step increment factor */
        //     const RealType r_max_step,   // m /* maximum allowed step in radial direction */
        //     const RealType z_minor_step, // m, /*maximum step within impermeable layers*/
        //     // eight vectors of the same size
        //     // values are in SI
        //     const VR &thickness,                   // meter
        //     const VR &ext_pressure,                // bar
        //     const VR &medium_compressibility,      // 1/Pa
        //     const VR &solid_heatconductivity,      // W/(m*K)
        //     const VR &porosity,                    // --
        //     const VR &permeability,                // m^2
        //     const VR &weights_stencils,            // -- /*rate distribution between layers*/
        //     const VR &is_perforated,               // {0, 1}, --
        //     const VR &from_coords,                 // coordinates of column corrosion, m
        //     const std::vector<ptrdiff_t> &to_layers,// -- /* ids of layers accepting the cross flow */
        //     const VR &solid_density,               // kg/(m^3)
        //     const VR &solid_specific_heatcapacity, // J/(kg*K)
        //     // geotherma
        //     const RealType z_top,     // m, /* z-coordinate of the top */
        //     const VR &geotherma_nodes, // m, /* nodes for geotherma interpolation */
        //     const VR &geotherma_vals,  // K, /* reference vals for interpolation */
        //     // temporal grid
        //     const RealType t_start,      // start time in seconds
        //     const VR &time_intervals,    // time intervals (in seconds) of const rates
        //     const RealType t_minor_step, // time step used for numerical integration
        //     // well
        //     const VR &well_rates,            // ~1.1E-3 m^3/s
        //     const VR &inlet_temperatures,     // K
        //     // casing
        //     // {fluid, tube, annulus, column, cementInner, cementOuter}
        //    // const std::array<MaterialProps, 6> &casing_data
        //    const json& data
        // );
        ~Wrapper();

        std::vector<RealType> get_times() const;
        // std::vector<std::vector<RealType>> get_temps() const;

    private:
        std::vector<std::vector<RealType>> t_radial_distribution;
        std::vector<RealType> time;
    };
}
#pragma warning(pop)