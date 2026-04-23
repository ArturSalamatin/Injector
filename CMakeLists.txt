# useful links
# https://cgold.readthedocs.io/en/latest/tutorials/libraries/static-shared.html
# https://cgold.readthedocs.io/en/latest/overview/cmake-can.html
# https://stackoverflow.com/questions/17511496/how-to-create-a-shared-library-with-cmake
# https://vector-of-bool.github.io/docs/vscode-cmake-tools/configuring.html
# https://coderefinery.github.io/cmake-workshop/
# https://coderefinery.github.io/cmake-workshop/flags-definitions-debugging/
# https://cmake.org/cmake/help/latest/guide/tutorial/Packaging%20Debug%20and%20Release.html
# https://coderefinery.github.io/cmake-workshop/fetch-content/

# https://cmake.org/cmake/help/latest/variable/CMAKE_BUILD_TYPE.html
# https://stackoverflow.com/questions/7724569/debug-vs-release-in-cmake
# https://stackoverflow.com/questions/7724569/debug-vs-release-in-cmake

# https://github.com/esufaev/Parallel-Operations-Toolkit
# https://github.com/Data-Analysis-Department/temp_calc/blob/py/build.cmd

# https://ps-group.github.io/cxx/cmake_cheatsheet
# https://batuhankoc.medium.com/use-cmake-to-create-and-use-dynamic-libraries-5f6498417b3c

# https://coderefinery.github.io/cmake-workshop/
# https://cliutils.gitlab.io/modern-cmake/
# https://cmake.org/cmake/help/v3.19/index.html

# to add submodule
# git submodule add https://github.com/google/googletest deps/gtest/
# git submodule add https://gitlab.com/libeigen/eigen deps/eigen/

cmake_minimum_required(VERSION 3.14)

project(InjectorGPN VERSION 1.0 LANGUAGES C CXX)

# specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(MSVC)
    add_compile_options(/Z7)
endif()

find_package(OpenMP)
    if (OPENMP_FOUND)
            message(STATUS "OpenMP Found") 
            set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
            set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
            set (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
            list(APPEND GPN_USE_LIST OPENMP) # GPN_USE_LIST may be required...
    else()
            message(STATUS "OpenMP NOT Found") 
    endif()
    
# Include nlohmann_json::nlohmann_json
include(${CMAKE_SOURCE_DIR}/cmake/JSON_lib.cmake)

add_subdirectory(LowCompressible)
add_subdirectory(GasProducer)

# enable testing
# enable_testing()
# process tests/CMakeLists.txt
# add_subdirectory(tests)

find_package(Doxygen OPTIONAL_COMPONENTS dot)

if(DOXYGEN_FOUND)
    configure_file(
        ${CMAKE_SOURCE_DIR}/.doxygen/Doxyfile.in
        ${CMAKE_BINARY_DIR}/.doxygen/Doxyfile
        @ONLY
    )

    configure_file(
        ${CMAKE_SOURCE_DIR}/.doxygen/Doxyfile-html.in
        ${CMAKE_BINARY_DIR}/.doxygen/Doxyfile-html
        @ONLY
    )

    find_program(PDFLATEX_EXECUTABLE pdflatex)

    find_program(PDFLATEX_EXECUTABLE pdflatex)

    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_BINARY_DIR}/.doxygen/Doxyfile
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File
            ${CMAKE_SOURCE_DIR}/.doxygen/patch_and_compile.ps1
            -LatexDir ${CMAKE_BINARY_DIR}/docs/latex
            -PdfLatex ${PDFLATEX_EXECUTABLE}
            -BinDir   ${CMAKE_BINARY_DIR}/bin/docs
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Generating PDF documentation with Doxygen"
        VERBATIM
    )

    file(WRITE ${CMAKE_BINARY_DIR}/.doxygen/run_doxygen_html.cmake
        "execute_process(\n"
        "    COMMAND \"${DOXYGEN_EXECUTABLE}\" \"${CMAKE_BINARY_DIR}/.doxygen/Doxyfile-html\"\n"
        "    WORKING_DIRECTORY \"${CMAKE_SOURCE_DIR}\"\n"
        "    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _r)\n"
        "message(\"\${_out}\")\n"
        "message(STATUS \"Doxygen HTML finished (exit: \${_r})\")\n"
        "file(WRITE \"${CMAKE_SOURCE_DIR}/docs/index.html\"\n"
        "\"<!DOCTYPE html>\\n\"\n"
        "\"<html>\\n\"\n"
        "\"<head>\\n\"\n"
        "\"  <meta charset=\\\"UTF-8\\\"/>\\n\"\n"
        "\"  <meta http-equiv=\\\"refresh\\\" content=\\\"0; url=html/index.html\\\"/>\\n\"\n"
        "\"  <title>InjectorGPN Documentation</title>\\n\"\n"
        "\"</head>\\n\"\n"
        "\"<body>\\n\"\n"
        "\"  <p>Redirecting to <a href=\\\"html/index.html\\\">documentation</a>...</p>\\n\"\n"
        "\"</body>\\n\"\n"
        "\"</html>\\n\")\n"
        "message(STATUS \"docs/index.html redirect created\")\n"
        "file(COPY \"${CMAKE_SOURCE_DIR}/docs/html\" DESTINATION \"${CMAKE_BINARY_DIR}/bin/docs\")\n"
        "file(COPY \"${CMAKE_SOURCE_DIR}/docs/index.html\" DESTINATION \"${CMAKE_BINARY_DIR}/bin/docs\")\n"
        "message(STATUS \"HTML docs copied to build/bin/docs/\")\n"
    )

    add_custom_target(docs-html
        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/.doxygen/run_doxygen_html.cmake
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Generating HTML documentation with Doxygen Awesome"
        VERBATIM
    )

    add_custom_target(all-artifacts
        COMMENT "Building all artifacts: PDF docs + HTML docs"
    )
    add_dependencies(all-artifacts docs-html)
    add_dependencies(docs-html docs)
endif()
