# project(InjectorGPNDLL VERSION 1.0 LANGUAGES C CXX)

################################################################
### create library.dll

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# Add the source files to the project
set(SOURCE_FILES
    Wrapper.cpp
)

# Add the header files to the project
set(HEADER_FILES
    Wrapper.h
)

if (MSVC)
    # error C1128: number of sections exceeded object file format limit: compile with /bigobj
    add_compile_options(/bigobj)
endif()

# Create the shared library (DLL)
add_library(LowCompressibleGPN SHARED ${HEADER_FILES}
    ${SOURCE_FILES})
target_link_libraries(LowCompressibleGPN PUBLIC nlohmann_json::nlohmann_json)
set_target_properties(LowCompressibleGPN PROPERTIES
    VERSION ${PROJECT_VERSION}
    PUBLIC_HEADER Wrapper.h
)
target_compile_definitions(LowCompressibleGPN PRIVATE MYLIBRARY_EXPORT)
target_include_directories(LowCompressibleGPN INTERFACE
    "${PROJECT_SOURCE_DIR}"
)
target_include_directories(LowCompressibleGPN PRIVATE
    "${PROJECT_SOURCE_DIR}"
)
# directory with Eigen headers
target_include_directories(
    LowCompressibleGPN PRIVATE 
      "${CMAKE_CURRENT_SOURCE_DIR}/../deps/eigen"
  )

################################################################
### create executable
add_executable(LowCompressible main.cpp)
target_link_libraries(LowCompressible PUBLIC LowCompressibleGPN)
target_link_libraries(LowCompressible PUBLIC nlohmann_json::nlohmann_json)

target_include_directories(LowCompressible PUBLIC
                          "${PROJECT_BINARY_DIR}"
                          )

# install section
install(TARGETS LowCompressible
    # copy *.exe file
    DESTINATION ${PROJECT_BINARY_DIR}/bin/LowCompressible
    )
install(TARGETS LowCompressibleGPN
    # copy *.dll file
    RUNTIME DESTINATION ${PROJECT_BINARY_DIR}/bin/LowCompressible
    # copy public header(s)
    PUBLIC_HEADER DESTINATION ${PROJECT_BINARY_DIR}/bin/LowCompressible
    )
install(TARGETS LowCompressibleGPN
    # copy *.dll file
    RUNTIME DESTINATION $<TARGET_FILE_DIR:LowCompressible>
    # copy public header(s)
    PUBLIC_HEADER DESTINATION $<TARGET_FILE_DIR:LowCompressible>
    )

install(FILES ${PROJECT_SOURCE_DIR}/tests/test_data/injector_launch.json
    DESTINATION ${PROJECT_BINARY_DIR}/bin/LowCompressible)
install(FILES ${PROJECT_SOURCE_DIR}/LowCompressible/separators.json
    DESTINATION ${PROJECT_BINARY_DIR}/bin/LowCompressible)

install(FILES ${PROJECT_SOURCE_DIR}/tests/test_data/injector_launch.json
    DESTINATION $<TARGET_FILE_DIR:LowCompressible>)
install(FILES ${PROJECT_SOURCE_DIR}/LowCompressible/separators.json
    DESTINATION $<TARGET_FILE_DIR:LowCompressible>)

# copy exe and dll to bin
add_custom_command(
    TARGET LowCompressible
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:LowCompressible>
        ${PROJECT_BINARY_DIR}/bin/LowCompressible/$<TARGET_FILE_NAME:LowCompressible>
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:LowCompressibleGPN>
        ${PROJECT_BINARY_DIR}/bin/LowCompressible/$<TARGET_FILE_NAME:LowCompressibleGPN>
    COMMENT "Copying LowCompressible binaries to bin directory."
)