#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <chrono>

#include <GasProducer/Defines.h>
#include <GasProducer/GasWrapper.h>

#include <nlohmann/json.hpp>

using VR = std::vector<RealType>;

using namespace std;
using json = nlohmann::json;

int main()
{
    ifstream f("gas_launch.json");
    json data = json::parse(f);

    cout << "GasProducer Simulator is started..." << endl;
    try
    {
        const auto t_start{chrono::high_resolution_clock::now()};
        GasProducer::Wrapper *instance = new GasProducer::Wrapper(data);
        const auto t_end{chrono::high_resolution_clock::now()};
        cout << "Elapsed time:                       " << (t_end - t_start).count() * 1E-9 << " seconds\n";
        delete instance;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        std::cout << "Press any key to exit..." << std::endl;
        getchar();
        return 1;
    }

    std::cout << "Simulation is finished.\nPress any key to exit..." << std::endl;
    getchar();

    return 0;
}
