#pragma once

#include <fstream>
#include <sstream>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

namespace GPN
{
    namespace GasPhase
    {
        struct GasPointFactory
        {
            static auto create(
                const PhasePointProperties::Viscosity &viscosity,
                const PhasePointProperties::Density &density,
                const PhasePointProperties::SpecificHeatCapacity &specific_heat_capacity,
                const PhasePointProperties::JouleThomson &joule_thomson,
                const PhasePointProperties::AdiabaticFactor &adiabatic_factor,
                const PhasePointProperties::HeatConductivity &heat_conductivity)
            {
                return PhasePointProperties::PointGas{
                    viscosity,
                    density,
                    specific_heat_capacity,
                    joule_thomson*1e-5,
                    adiabatic_factor,
                    heat_conductivity};
            }
        };

        struct GasFieldFactory
        {
            static auto create(
                const std::string &viscosity_path,
                const std::string &density_path,
                const std::string &specific_heat_capacity_path,
                const std::string &JT_path,
                const std::string &adiabatic_path,
                const PhasePointProperties::HeatConductivity &heat_conductivity)
            {
                return PhaseFieldProperties::FieldGas{
                    make_viscosity(viscosity_path),
                    make_density(density_path),
                    make_specific_heat_capacity(specific_heat_capacity_path),
                    make_joule_thomson(JT_path),
                    make_adiabatic_factor(adiabatic_path),
                    heat_conductivity};
            }

            static auto create(
                const PhaseFieldProperties::Viscosity &viscosity,
                const PhaseFieldProperties::Density &density,
                const PhaseFieldProperties::SpecificHeatCapacity &specific_heat_capacity,
                const PhaseFieldProperties::JouleThomson &joule_thomson,
                const PhaseFieldProperties::AdiabaticFactor &adiabatic_factor,
                const PhasePointProperties::HeatConductivity &heat_conductivity)
            {
                return PhaseFieldProperties::FieldGas{
                    viscosity,
                    density,
                    specific_heat_capacity,
                    joule_thomson,
                    adiabatic_factor,
                    heat_conductivity};
            }

        private:
            static auto parse_file(const auto &path)
            {
                std::ifstream f{path};
                if (f.is_open())
                {
                    std::string line;
                    std::vector<RealType> values;
                    ptrdiff_t rows{0ull};
                    ptrdiff_t cols{0ull};

                    // read a line from file f
                    while (std::getline(f, line))
                    {
                        // assign line to string stream
                        std::stringstream lineStream(line);
                        std::string cell;
                        ptrdiff_t current_cols{0ull};
                        // split a line into strings of numbers separated by comma
                        while (std::getline(lineStream, cell, ','))
                        {
                            try
                            {
                                values.push_back(std::stod(cell));
                                ++current_cols;
                            }
                            catch ([[maybe_unused]] const std::exception &e)
                            {
                                // Handle non-numeric data or other parsing errors if necessary
                                std::cerr << "Error converting value: " << cell << " in row " << rows + 1 << std::endl;
                            }
                        }

                        if (rows == 0)
                        {
                            cols = current_cols;
                        }
                        else if (cols != current_cols)
                        {
                            throw std::runtime_error("Inconsistent number of columns in file: " + path);
                        }
                        ++rows;
                    }
                    f.close();

                    const Eigen::MatrixX<RealType> out{
                        Eigen::Map<const Eigen::Matrix<RealType, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>>{
                            values.data(), rows, cols}};

                    return out;
                }
                else
                {
                    throw std::runtime_error("File with table property is not found: " + path);
                }
            }

            static auto make_property(const auto &path, const RealType factor = 1.0)
            {
                const auto table{parse_file(path)};
                const ColumnTD::T T{table.col(0ll).tail(table.rows() - 1ll)};
                const ColumnTD::P P{table.row(0ll).tail(table.cols() - 1ll)};
                const Eigen::MatrixX<RealType> data{table.bottomRightCorner(table.rows() - 1ll, table.cols() - 1ll)};
                verify_temperature(T, path);
                verify_pressure(P, path);
                return PhaseFieldProperties::SomePhaseTableProperty{T, P, data*factor};
            }

            static auto make_viscosity(const auto &path)
            {
                return PhaseFieldProperties::Viscosity{make_property(path)};
            }
            static auto make_density(const auto &path)
            {
                return PhaseFieldProperties::Density{make_property(path)};
            }
            static auto make_specific_heat_capacity(const auto &path)
            {
                return PhaseFieldProperties::SpecificHeatCapacity{make_property(path)};
            }
            static auto make_joule_thomson(const auto &path)
            {
                return PhaseFieldProperties::JouleThomson{make_property(path, 1e-5)};
            }
            static auto make_adiabatic_factor(const auto &path)
            {
                return PhaseFieldProperties::AdiabaticFactor{make_property(path)};
            }

            static void verify_temperature(const auto &T, const auto &path)
            {
                try
                {
                    const auto t_step{T(1ll) - T(0ll)};
                    if (t_step < 0.0)
                        throw std::runtime_error("Temperature step is negative in file " + path);
                    for (auto row{2ll}; row < T.rows(); ++row)
                    {
                        const auto step{T(row) - T(row - 1ll)};
                        if (step < 0.0)
                            throw std::runtime_error("Temperature step is negative in file " + path);
                        if (std::abs(step - t_step) > 1E-10 * (step + t_step))
                            throw std::runtime_error("Temperature step is not uniform in file " + path);
                    }
                }
                catch (const std::exception &e)
                {
                    std::cerr << e.what();
                }
            }
            static void verify_pressure(const auto &P, const auto &path)
            {
                try
                {
                    const auto p_step{P(1ll) - P(0ll)};
                    if (p_step < 0.0)
                        throw std::runtime_error("Pressure step is negative in file " + path);
                    for (auto row{2ll}; row < P.rows(); ++row)
                    {
                        const auto step{P(row) - P(row - 1ll)};
                        if (step < 0.0)
                            throw std::runtime_error("Pressure step is negative in file " + path);
                        if (std::abs(step - p_step) > 1E-10 * (step + p_step))
                            throw std::runtime_error("Pressure step is not uniform in file " + path);
                    }
                }
                catch (const std::exception &e)
                {
                    std::cerr << e.what();
                }
            }
        };

        struct TableLinearPropertyFactory
        {
            TableLinearPropertyFactory(
                const auto t_min, const auto t_max,
                const auto p_min, const auto p_max,
                const auto a, const auto b, const auto c)
                : a{a}, b{b}, c{c},
                  t_min{t_min}, t_max{t_max},
                  p_min{p_min}, p_max{p_max}
            {
            }

            PhaseFieldProperties::SomePhaseTableProperty
            create_linear(const auto t_size, const auto p_size)
            {
                using namespace GPN;
                Eigen::ArrayX<RealType> T(t_size + 1ll), P(p_size + 1ll);
                const RealType t_step{(t_max - t_min) / t_size},
                    p_step{(p_max - p_min) / p_size};
                for (auto row{0ll}; row < T.rows(); ++row)
                    T(row) = t_min + t_step * row;
                for (auto row{0ll}; row < P.rows(); ++row)
                    P(row) = p_min + p_step * row;

                Eigen::ArrayXX<RealType> table(T.rows(), P.rows());
                for (auto col{0ll}; col < P.rows(); ++col)
                    for (auto row{0ll}; row < T.rows(); ++row)
                    {
                        table(row, col) = (*this)(T(row), P(col));
                    }
                return {ColumnTD::T{T}, ColumnTD::P{P}, table};
            }

            const GPN::RealType operator()(const RealType T, const RealType P)
            {
                return c * (1 - T / a - P / b);
            }
            const GPN::RealType D_DT(const RealType T, const RealType P)
            {
                return -c / a;
            }
            const GPN::RealType D_DP(const RealType T, const RealType P)
            {
                return -c / b;
            }

            const GPN::RealType a, b, c, t_min, t_max, p_min, p_max;
        };

    } // GasPhase
} // GPN
