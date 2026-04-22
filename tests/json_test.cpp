/**
 * @file json_test.cpp
 * @brief Тест чтения конфигурационного JSON-файла: проверка корректности
 *        считанных параметров флюида, коллектора, сетки и истории закачки.
 */
#include <fstream>
#include <iostream>
#include <vector>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <catch2/catch_test_macros.hpp>


using json = nlohmann::json;
using namespace std;
/** @brief Тест разбора JSON: проверяет значения всех ключевых полей файла
 *         json_test_data.json — массив, параметры флюида, коллектора, сетки и истории. */
TEST_CASE("json_test")
{
    ifstream f("json_test_data.json");
    if(!f.is_open())
    {
        cout << "cwd: " << filesystem::current_path() << endl;
    }

    REQUIRE(f.is_open());
    json data = json::parse(f);

    std::vector<double> v = data["array"];

    CHECK(v[0] == 0.0);
    CHECK(v[1] == 1.5);
    CHECK(v[2] == 2.0);

    CHECK(data["fluid"]["density"] == 1.0);
    CHECK(data["fluid"]["viscosity"] == 1.0);
    CHECK(data["fluid"]["specificHeatCapacity"] == 1.0);

    CHECK(data["collector"]["nLayers"] == 10);
    CHECK(data["collector"]["thickness"] == 1.0);
    CHECK(data["collector"]["porosity"] == 1.0);
    CHECK(data["collector"]["permeability"] == 1.0);
    CHECK(data["collector"]["heatConductivity"] == 1.0);
    CHECK(data["collector"]["solidDensity"] == 1.0);
    CHECK(data["collector"]["soidSpecificHeatCapacity"] == 1.0);
    CHECK(data["collector"]["initTemperature"] == 0.0);

    CHECK(data["grid"]["ztop"] == 0.0);
    CHECK(data["grid"]["z_step"] == 1.0);
    CHECK(data["grid"]["r_start"] == 1.0);
    CHECK(data["grid"]["r_end"] == 5.0);
    CHECK(data["grid"]["rnodes"] == 15);
    
    CHECK(data["history"]["t_start"] == 0.0);
    CHECK(data["history"]["t_end"] == 0.65);
    CHECK(data["history"]["t_step"] == 0.1);
    CHECK(data["history"]["wellRate"] == 2.0);
    CHECK(data["history"]["inletTemp"] == 1.0);
}
