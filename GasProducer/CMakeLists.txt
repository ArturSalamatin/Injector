# project(InjectorGPNDLL VERSION 1.0 LANGUAGES C CXX)

################################################################
### create library.dll

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# Add the source files to the project
set(SOURCE_FILES
    GasWrapper.cpp
)

# Add the header files to the project
set(HEADER_FILES
    GasWrapper.h
)

if (MSVC)
    # error C1128: number of sections exceeded object file format limit: compile with /bigobj
    add_compile_options(/bigobj)
endif()

# Create the shared library (DLL)
add_library(GasProducerGPN SHARED ${HEADER_FILES}
    ${SOURCE_FILES})
target_link_libraries(GasProducerGPN PUBLIC nlohmann_json::nlohmann_json)
set_target_properties(GasProducerGPN PROPERTIES
    VERSION ${PROJECT_VERSION}
    PUBLIC_HEADER GasWrapper.h
)
target_compile_definitions(GasProducerGPN PRIVATE MYLIBRARY_EXPORT)
target_include_directories(GasProducerGPN INTERFACE
    "${PROJECT_SOURCE_DIR}"
)
target_include_directories(GasProducerGPN PRIVATE
    "${PROJECT_SOURCE_DIR}"
)
# directory with Eigen headers
target_include_directories(
    GasProducerGPN PRIVATE 
      "${CMAKE_CURRENT_SOURCE_DIR}/../deps/eigen"
  )

################################################################
### create executable
add_executable(GasProducer gas_main.cpp)
target_link_libraries(GasProducer PUBLIC GasProducerGPN)
target_link_libraries(GasProducer PUBLIC nlohmann_json::nlohmann_json)

target_include_directories(GasProducer PUBLIC
                          "${PROJECT_BINARY_DIR}"
                          )

# install section
install(TARGETS GasProducer
    # copy *.exe file
    DESTINATION ${PROJECT_BINARY_DIR}/bin/GasProducer
    )
install(TARGETS GasProducerGPN
    # copy *.dll file
    RUNTIME DESTINATION ${PROJECT_BINARY_DIR}/bin/GasProducer
    # copy public header(s)
    PUBLIC_HEADER DESTINATION ${PROJECT_BINARY_DIR}/bin/GasProducer
    )
install(TARGETS GasProducerGPN
    # copy *.dll file
    RUNTIME DESTINATION $<TARGET_FILE_DIR:GasProducer>
    # copy public header(s)
    PUBLIC_HEADER DESTINATION $<TARGET_FILE_DIR:GasProducer>
    )
    
install(FILES ${PROJECT_SOURCE_DIR}/tests/test_data/gas_launch.json
    DESTINATION ${PROJECT_BINARY_DIR}/bin/GasProducer)
install(FILES ${PROJECT_SOURCE_DIR}/GasProducer/separators.json
    DESTINATION ${PROJECT_BINARY_DIR}/bin/GasProducer)

install(FILES ${PROJECT_SOURCE_DIR}/tests/test_data/gas_launch.json
    DESTINATION $<TARGET_FILE_DIR:GasProducer>)
install(FILES ${PROJECT_SOURCE_DIR}/GasProducer/separators.json
    DESTINATION $<TARGET_FILE_DIR:GasProducer>)

# copy exe and dll to bin
add_custom_command(
    TARGET GasProducer
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:GasProducer>
        ${PROJECT_BINARY_DIR}/bin/GasProducer/$<TARGET_FILE_NAME:GasProducer>
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:GasProducerGPN>
        ${PROJECT_BINARY_DIR}/bin/GasProducer/$<TARGET_FILE_NAME:GasProducerGPN>
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/GasProducer/separators.json
        ${PROJECT_BINARY_DIR}/bin/GasProducer/separators.json
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/GasProducer/separators.json
        $<TARGET_FILE_DIR:GasProducer>/separators.json
    COMMENT "Copying GasProducer binaries to bin directory."
)

# copy tables for viscosity, density and specific_heat_capacity
add_custom_command(
    TARGET GasProducer
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/density.csv
        ${PROJECT_BINARY_DIR}/bin/GasProducer/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/viscosity.csv
        ${PROJECT_BINARY_DIR}/bin/GasProducer/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/specific_heat_capacity.csv
        ${PROJECT_BINARY_DIR}/bin/GasProducer/input/specific_heat_capacity.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/density.csv
        $<TARGET_FILE_DIR:GasProducer>/input/density.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/viscosity.csv
        $<TARGET_FILE_DIR:GasProducer>/input/viscosity.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/specific_heat_capacity.csv
        $<TARGET_FILE_DIR:GasProducer>/input/specific_heat_capacity.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/joule_thomson.csv
        $<TARGET_FILE_DIR:GasProducer>/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/adiabatic_factor.csv
        $<TARGET_FILE_DIR:GasProducer>/input/adiabatic_factor.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/joule_thomson.csv
        ${PROJECT_BINARY_DIR}/bin/GasProducer/input/joule_thomson.csv
    COMMAND ${CMAKE_COMMAND} -E copy
        ${PROJECT_SOURCE_DIR}/tests/test_data/adiabatic_factor.csv
        ${PROJECT_BINARY_DIR}/bin/GasProducer/input/adiabatic_factor.csv
    COMMENT "Copying tables to output directory of GasProducer.\n"
)