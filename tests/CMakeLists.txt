# https://google.github.io/googletest/primer.html
# https://habr.com/ru/articles/667880/
# https://habr.com/ru/articles/119090/

cmake_minimum_required(VERSION 4.1.1)

# create a variable called project_name and set it to the string "injector_test"
set (project_name injector_test)
project(${project_name})

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) # Ensure strict C++ standard conformance
# Tell CMake that we explicitly want `import std`. This will initialize the
# property on all targets declared after this to 1
# set(CMAKE_CXX_MODULE_STD 1)

# Include Catch2
include(${CMAKE_SOURCE_DIR}/cmake/Catch2.cmake)
# Include nlohmann_json::nlohmann_json
include(${CMAKE_SOURCE_DIR}/cmake/JSON_lib.cmake)
# add macro with add_catch2_test definition
include(${CMAKE_SOURCE_DIR}/cmake/AddTest.cmake)

# Enable CTest
include(CTest)
include(Catch)
# catch_discover_tests(tests)

# include_directories("${CMAKE_CURRENT_SOURCE_DIR}/..") 

# Create test executable
add_catch2_test(modules_test)
# target_sources(uses_std
#   PRIVATE
#     uses_std.cxx)

