/**
 * main.cpp
 * 
 * Entry point for the cache simulator.
 * Handles command-line arguments, configuration parsing, and execution.
 */

#include "cache/Cache.hpp"
#include "utils/error.hpp"
#include "utils/utils.hpp"

#include <memory>
#include <fstream>
#include <iostream>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace std;


/**
 * Main function for the cache simulator
 * 
 * Expected arguments:
 * 1. Path to JSON configuration file
 * 2. Path to memory trace file
 * 
 * @return 0 on success, 1 on error
 */
int main(int argc, char* argv[])
{
    // Validate command line arguments
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <config_file> <trace_file>\n";
        return 1;
    }

    string configPath{argv[1]};
    string tracePath{argv[2]};

    // 1. Parse the JSON configuration file
    json j_config = parseJson(configPath);

    // 2. Initialise the cache hierarchy
    unique_ptr<Cache> cachePtr = initializeCache(j_config);

    // 3. Run the simulation with the trace file
    cachePtr = run(move(cachePtr), tracePath);

    // 4. Output simulation results as JSON to stdout
    std::cout << cachePtr->toJson().dump(4) << std::endl;
    
    return 0;
}