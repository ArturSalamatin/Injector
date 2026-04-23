/**
 * @file GasFactory.hpp
 * @brief Фабрики для создания объектов газовой фазы с точечными и табличными свойствами.
 * @details Определяет GasPointFactory (постоянные свойства) и GasFieldFactory
 *          (свойства из CSV-файлов с билинейной интерполяцией по T и P).
 *          Также содержит вспомогательный класс TableLinearPropertyFactory
 *          для генерации линейных табличных свойств.
 */
#pragma once

#include <fstream>
#include <sstream>

#include <Injector/Grids/Defines.h>
#include <Injector/Model/Phases/GasPhaseProperties.hpp>

namespace GPN
{
    namespace GasPhase
    {
        /**
         * @brief Фабрика газа с точечными (константными) свойствами.
         * @details Создаёт объект PointGas из скалярных физических свойств.
         */
        struct GasPointFactory
        {
            /**
             * @brief Создаёт объект PointGas из скалярных свойств.
             * @details Коэффициент Джоуля–Томсона масштабируется на 1e-5 для перевода К/бар → К/Па.
             * @param viscosity Динамическая вязкость газа [Па·с].
             * @param density Плотность газа [кг/м³].
             * @param specific_heat_capacity Удельная теплоёмкость газа [Дж/(кг·К)].
             * @param joule_thomson Коэффициент Джоуля–Томсона [К/бар].
             * @param adiabatic_factor Адиабатический множитель [безразмерный].
             * @param heat_conductivity Теплопроводность газа [Вт/(м·К)].
             * @return Объект PhasePointProperties::PointGas.
             */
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

        /**
         * @brief Фабрика газа с табличными свойствами, загружаемыми из CSV-файлов.
         * @details Читает CSV-файлы формата «первая строка — давления, первый столбец — температуры,
         *          остальное — значения свойства». Выполняет верификацию равномерности шага
         *          по T и P. Коэффициент Джоуля–Томсона масштабируется на 1e-5.
         */
        struct GasFieldFactory
        {
            /**
             * @brief Создаёт FieldGas из путей к CSV-файлам табличных свойств.
             * @param viscosity_path Путь к файлу вязкости.
             * @param density_path Путь к файлу плотности.
             * @param specific_heat_capacity_path Путь к файлу удельной теплоёмкости.
             * @param JT_path Путь к файлу коэффициента Джоуля–Томсона [К/бар].
             * @param adiabatic_path Путь к файлу адиабатического множителя [безразмерный].
             * @param heat_conductivity Константная теплопроводность газа [Вт/(м·К)].
             * @return Объект PhaseFieldProperties::FieldGas.
             */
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

            /**
             * @brief Создаёт FieldGas из уже построенных табличных свойств.
             * @param viscosity Табличная вязкость.
             * @param density Табличная плотность.
             * @param specific_heat_capacity Табличная удельная теплоёмкость.
             * @param joule_thomson Табличный коэффициент Джоуля–Томсона.
             * @param adiabatic_factor Табличный адиабатический множитель.
             * @param heat_conductivity Константная теплопроводность газа.
             * @return Объект PhaseFieldProperties::FieldGas.
             */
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
            /**
             * @brief Разбирает CSV-файл и возвращает матрицу значений.
             * @details Первая строка — заголовок давлений, первый столбец — температуры.
             * @param path Путь к CSV-файлу.
             * @return Eigen::MatrixX<RealType> со считанными данными.
             */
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

            /**
             * @brief Создаёт объект SomePhaseTableProperty из файла с применением масштабного коэффициента.
             * @param path Путь к CSV-файлу.
             * @param factor Масштабный коэффициент, применяемый к данным таблицы (по умолчанию 1.0).
             * @return Объект PhaseFieldProperties::SomePhaseTableProperty.
             */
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

            /**
             * @brief Создаёт табличную вязкость из файла.
             * @param path Путь к CSV-файлу вязкости.
             * @return Объект PhaseFieldProperties::Viscosity.
             */
            static auto make_viscosity(const auto &path)
            {
                return PhaseFieldProperties::Viscosity{make_property(path)};
            }
            /**
             * @brief Создаёт табличную плотность из файла.
             * @param path Путь к CSV-файлу плотности.
             * @return Объект PhaseFieldProperties::Density.
             */
            static auto make_density(const auto &path)
            {
                return PhaseFieldProperties::Density{make_property(path)};
            }
            /**
             * @brief Создаёт табличную удельную теплоёмкость из файла.
             * @param path Путь к CSV-файлу удельной теплоёмкости.
             * @return Объект PhaseFieldProperties::SpecificHeatCapacity.
             */
            static auto make_specific_heat_capacity(const auto &path)
            {
                return PhaseFieldProperties::SpecificHeatCapacity{make_property(path)};
            }
            /**
             * @brief Создаёт табличный коэффициент Джоуля–Томсона из файла.
             * @details Применяет масштабный коэффициент 1e-5 для перевода К/бар → К/Па.
             * @param path Путь к CSV-файлу коэффициента Джоуля–Томсона.
             * @return Объект PhaseFieldProperties::JouleThomson.
             */
            static auto make_joule_thomson(const auto &path)
            {
                return PhaseFieldProperties::JouleThomson{make_property(path, 1e-5)};
            }
            /**
             * @brief Создаёт табличный адиабатический множитель из файла.
             * @param path Путь к CSV-файлу адиабатического множителя.
             * @return Объект PhaseFieldProperties::AdiabaticFactor.
             */
            static auto make_adiabatic_factor(const auto &path)
            {
                return PhaseFieldProperties::AdiabaticFactor{make_property(path)};
            }

            /**
             * @brief Проверяет, что ось температур в файле является равномерной и возрастающей.
             * @param T Ось температур.
             * @param path Путь к файлу (для сообщений об ошибках).
             */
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
            /**
             * @brief Проверяет, что ось давлений в файле является равномерной и возрастающей.
             * @param P Ось давлений.
             * @param path Путь к файлу (для сообщений об ошибках).
             */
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

        /**
         * @brief Вспомогательная фабрика табличного линейного свойства газа.
         * @details Генерирует табличное свойство по формуле f(T, P) = c × (1 - T/a - P/b)
         *          на равномерной сетке (T, P). Используется в тестах для создания
         *          аналитически заданных свойств с известными производными.
         */
        struct TableLinearPropertyFactory
        {
            /**
             * @brief Конструктор фабрики линейного свойства.
             * @param t_min Минимальная температура сетки.
             * @param t_max Максимальная температура сетки.
             * @param p_min Минимальное давление сетки.
             * @param p_max Максимальное давление сетки.
             * @param a Характерный масштаб по температуре в знаменателе.
             * @param b Характерный масштаб по давлению в знаменателе.
             * @param c Амплитудный коэффициент линейного свойства.
             */
            TableLinearPropertyFactory(
                const auto t_min, const auto t_max,
                const auto p_min, const auto p_max,
                const auto a, const auto b, const auto c)
                : a{a}, b{b}, c{c},
                  t_min{t_min}, t_max{t_max},
                  p_min{p_min}, p_max{p_max}
            {
            }

            /**
             * @brief Генерирует объект SomePhaseTableProperty на равномерной сетке.
             * @param t_size Число интервалов по оси температур.
             * @param p_size Число интервалов по оси давлений.
             * @return Объект PhaseFieldProperties::SomePhaseTableProperty с линейными значениями.
             */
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

            /**
             * @brief Значение линейного свойства в точке (T, P).
             * @param T Температура.
             * @param P Давление.
             * @return c × (1 - T/a - P/b).
             */
            const GPN::RealType operator()(const RealType T, const RealType P)
            {
                return c * (1 - T / a - P / b);
            }
            /**
             * @brief Аналитическая частная производная линейного свойства по температуре.
             * @param T Температура (не используется).
             * @param P Давление (не используется).
             * @return -c / a.
             */
            const GPN::RealType D_DT(const RealType T, const RealType P)
            {
                return -c / a;
            }
            /**
             * @brief Аналитическая частная производная линейного свойства по давлению.
             * @param T Температура (не используется).
             * @param P Давление (не используется).
             * @return -c / b.
             */
            const GPN::RealType D_DP(const RealType T, const RealType P)
            {
                return -c / b;
            }

            /** @brief Характерный масштаб по температуре в знаменателе. */
            const GPN::RealType a;
            /** @brief Характерный масштаб по давлению в знаменателе. */
            const GPN::RealType b;
            /** @brief Амплитудный коэффициент линейного свойства. */
            const GPN::RealType c;
            /** @brief Минимальная температура области определения. */
            const GPN::RealType t_min;
            /** @brief Максимальная температура области определения. */
            const GPN::RealType t_max;
            /** @brief Минимальное давление области определения. */
            const GPN::RealType p_min;
            /** @brief Максимальное давление области определения. */
            const GPN::RealType p_max;
        };

    } // GasPhase
} // GPN
