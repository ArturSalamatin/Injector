#pragma once

#include <fstream>
#include <iostream>
#include <filesystem>

void create_dirs()
{
    using namespace std;
    namespace fs = std::filesystem;

    if (!fs::is_directory("output") || !fs::exists("output")) // Check if src folder exists
    {
        fs::create_directory("output"); // create src folder
    }
    if (!fs::is_directory("output/pressure") || !fs::exists("output/pressure")) // Check if src folder exists
    {
        fs::create_directory("output/pressure"); // create src folder
    }
    if (!fs::is_directory("output/rate") || !fs::exists("output/rate")) // Check if src folder exists
    {
        fs::create_directory("output/rate"); // create src folder
    }
    if (!fs::is_directory("output/well") || !fs::exists("output/well")) // Check if src folder exists
    {
        fs::create_directory("output/well"); // create src folder
    }
}