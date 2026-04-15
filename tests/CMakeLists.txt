# https://google.github.io/googletest/primer.html
# https://habr.com/ru/articles/667880/
# https://habr.com/ru/articles/119090/

cmake_minimum_required(VERSION 3.14)

# create a variable called project_name and set it to the string "injector_test"
set (project_name injector_test)
project(${project_name})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Resolve cmake/ directory: works both from repo root and from tests/ subdirectory
if(NOT DEFINED REPO_ROOT)
  set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
endif()

# Include Catch2
include(${REPO_ROOT}/cmake/Catch2.cmake)
# Include nlohmann_json::nlohmann_json
include(${REPO_ROOT}/cmake/JSON_lib.cmake)
# add macro with add_catch2_test definition
include(${REPO_ROOT}/cmake/AddTest.cmake)

# Enable CTest
include(CTest)
include(Catch)
# catch_discover_tests(tests)

# include_directories("${CMAKE_CURRENT_SOURCE_DIR}/..") 

# Create test executable
add_catch2_test(stride_test)
add_catch2_test(json_test)

add_catch2_test(water_test)
add_catch2_test(casing_test)
add_catch2_test(cross_flow_test)

add_catch2_test(grid_test)
add_catch2_test(initialstate_test)
add_catch2_test(incompressible_fluid_field_test)
add_catch2_test(compressible_fluid_field_RFP_control_test)
add_custom_command(
    TARGET compressible_fluid_field_RFP_control_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/test_data/heatflow_test_data.json
        $<TARGET_FILE_DIR:compressible_fluid_field_RFP_control_test>/heatflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/test_data/heatflow_test_data.json
        ${PROJECT_BINARY_DIR}/heatflow_test_data.json
    COMMENT "Copying heatflow_test_data.json to output directory of compressible_fluid_field_RFP_control_test."
)
add_catch2_test(compressible_fluid_field_bottom_pressure_control_test)
add_catch2_test(compressible_fluid_field_rate_control_test)

add_catch2_test(heat_compressible_fluid_field_RFP_control_test)

add_catch2_test(boundaryconditions_test)
add_catch2_test(interpolator_test)

add_catch2_test(basesplit_test)
add_catch2_test(splitx_test)
add_catch2_test(splity_test)

add_catch2_test(well_test)
add_catch2_test(apply_well_test)
add_catch2_test(flowfield_test)
add_catch2_test(hydrodynamicsolver_test)

add_catch2_test(splitting_solver_constvalProblem)

add_catch2_test(horizontalflow_test)
add_catch2_test(HeatFlow_test)

add_catch2_test(history_test)
add_catch2_test(geotherma_test)
add_catch2_test(hydrostatic_pressure_test)


# Shared custom target: copies common test data to ${PROJECT_BINARY_DIR} once (no race condition)
set(TEST_DATA_SRC ${CMAKE_CURRENT_SOURCE_DIR}/test_data)
add_custom_target(copy_shared_test_data
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        ${PROJECT_BINARY_DIR}/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_BINARY_DIR}/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        ${PROJECT_BINARY_DIR}/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        ${PROJECT_BINARY_DIR}/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        ${PROJECT_BINARY_DIR}/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        ${PROJECT_BINARY_DIR}/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        ${PROJECT_BINARY_DIR}/input/specific_heat_capacity.csv
    COMMENT "Copying shared test data to ${PROJECT_BINARY_DIR}"
)

add_catch2_test(thermodynamic_parameters_test)
add_dependencies(thermodynamic_parameters_test copy_shared_test_data)
add_custom_command(
    TARGET thermodynamic_parameters_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:thermodynamic_parameters_test>/gasflow_test_data.json
    COMMENT "Copying gasflow_test_data.json to output directory of thermodynamic_parameters_test."
)

add_catch2_test(GasFlow_test)
add_dependencies(GasFlow_test copy_shared_test_data)
add_custom_command(
    TARGET GasFlow_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:GasFlow_test>/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:GasFlow_test>/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        $<TARGET_FILE_DIR:GasFlow_test>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        $<TARGET_FILE_DIR:GasFlow_test>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        $<TARGET_FILE_DIR:GasFlow_test>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        $<TARGET_FILE_DIR:GasFlow_test>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:GasFlow_test>/input/specific_heat_capacity.csv
    COMMENT "Copying gasflow_test_data.json and tables to output directory of GasFlow_test."
)

add_catch2_test(gas_field_SurfaceRate_control_test)
add_dependencies(gas_field_SurfaceRate_control_test copy_shared_test_data)
add_custom_command(
    TARGET gas_field_SurfaceRate_control_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:gas_field_SurfaceRate_control_test>/input/specific_heat_capacity.csv
    COMMENT "Copying test data to output directory of gas_field_SurfaceRate_control_test."
)

add_catch2_test(gas_field_SurfacePressure_control_test)
add_dependencies(gas_field_SurfacePressure_control_test copy_shared_test_data)
add_custom_command(
    TARGET gas_field_SurfacePressure_control_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:gas_field_SurfacePressure_control_test>/input/specific_heat_capacity.csv
    COMMENT "Copying test data to output directory of gas_field_SurfacePressure_control_test."
)

add_catch2_test(gas_field_RFP_control_test)
add_dependencies(gas_field_RFP_control_test copy_shared_test_data)
add_custom_command(
    TARGET gas_field_RFP_control_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:gas_field_RFP_control_test>/input/specific_heat_capacity.csv
    COMMENT "Copying test data to output directory of gas_field_RFP_control_test."
)

add_catch2_test(gas_field_BHP_control_test)
add_dependencies(gas_field_BHP_control_test copy_shared_test_data)
add_custom_command(
    TARGET gas_field_BHP_control_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/gasflow_test_data.json
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/gasflow_test_data.json
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/adiabatic_factor.csv
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/joule_thomson.csv
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/density.csv
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/viscosity.csv
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:gas_field_BHP_control_test>/input/specific_heat_capacity.csv
    COMMENT "Copying test data to output directory of gas_field_BHP_control_test."
)


add_custom_command(
    TARGET json_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/json_test_data.json
        $<TARGET_FILE_DIR:json_test>/json_test_data.json
    COMMENT "Copying json_test_data.json to output directory of json_test."
)

add_custom_command(
    TARGET HeatFlow_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/heatflow_test_data.json
        $<TARGET_FILE_DIR:HeatFlow_test>/heatflow_test_data.json
    COMMENT "Copying heatflow_test_data.json to output directory of HeatFlow_test."
)

add_custom_command(
    TARGET apply_well_test
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/apply_well_test_data.json
        $<TARGET_FILE_DIR:apply_well_test>/apply_well_test_data.json
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${TEST_DATA_SRC}/cross_flow_test_data.json
        $<TARGET_FILE_DIR:apply_well_test>/cross_flow_test_data.json
    COMMENT "Copying test data to output directory of apply_well_test."
)


