#include "cache/Cache.hpp"
#include "utils/utils.hpp"

#include <catch2/catch_amalgamated.hpp>
#include <nlohmann/json.hpp>
#include <string>
#include <fstream>
#include <iostream>


using namespace std;
using json = nlohmann::json;

unique_ptr<Cache> test(string configPath, string tracePath) {
    json j_config = parseJson(configPath);
    unique_ptr<Cache> cachePtr = initializeCache(j_config);
    cachePtr = run(move(cachePtr), tracePath);
    return cachePtr;
}

string prefix {"/cs/studres/CS4202/Coursework/P1-CacheSim/"};
string configDir {"sample-inputs/"};
string traceDir {"trace-files/"};
string outputDir {"sample-outputs/"};

// Helper function to generate test name
string generateTestName(const string& traceName, const string& configName) {
    return "output-" + traceName + "-" + configName;
}


// 存储每个trace对应的有效配置
map<string, vector<string>> validCombinations = {
    {"bwaves", {"direct", "l1l2l3", "l1l2l3direct"}},
    {"cactusbssn", {"direct"}},
    {"exchange2", {"l1l2", "l1l2direct"}},
    {"gcc", {"l1l2", "l1l2direct"}},
    {"leela", {"full_lfu", "full_lru", "full_rr", "l1l2l3", "l1l2l3direct"}},
    {"povray", {"l1l2", "l1l2direct"}},
    {"wrf", {"l1l2", "l1l2direct"}},
    {"xz", {"_2way_lfu", "_2way_lru", "_2way_rr", "l1l2l3", "l1l2l3direct"}}
};

// General test function
void runCacheTest(const string& traceName, const string& configName) {
    string testName = generateTestName(traceName, configName);
    string configPath = prefix + configDir + configName + ".json";
    string tracePath = prefix + traceDir + traceName + ".out";
    string outputPath = prefix + outputDir + testName + ".json";

    INFO("Testing configuration: " + configPath);
    INFO("Testing trace file: " + tracePath);
    INFO("Testing against output: " + outputPath);

    // Run access test
    unique_ptr<Cache> cachePtr = test(configPath, tracePath);
    json j_output = cachePtr->toJson();
    json j_trueOutput = parseJson(outputPath);

    // Check main memory accesses
    REQUIRE(j_output.at("main_memory_accesses") == j_trueOutput.at("main_memory_accesses"));

    // Check cache sizes match
    REQUIRE(j_output.at("caches").size() == j_trueOutput.at("caches").size());

    // Check individual cache statistics
    for(size_t i = 0; i < j_output.at("caches").size(); i++) {
        INFO("Checking cache level " + to_string(i));
        REQUIRE(j_output.at("caches")[i].at("hits") == j_trueOutput.at("caches")[i].at("hits"));
        REQUIRE(j_output.at("caches")[i].at("misses") == j_trueOutput.at("caches")[i].at("misses"));
        REQUIRE(j_output.at("caches")[i].at("name") == j_trueOutput.at("caches")[i].at("name"));
    }
}


// Generate test cases for each combination
TEST_CASE("Cache Tests", "[cache]") {
    for(const auto& [traceName, configs] : validCombinations) {
        for(const auto& configName : configs) {
            SECTION("Testing " + traceName + " with " + configName) {
                runCacheTest(traceName, configName);
            }
        }
    }
}




// TEST_CASE("output-bwaves-direct", "[Sample]") {
//     string configPath = "test_input/direct.json";
//     string tracePath = "test_input/bwaves.out";
//     string outputPath = "test_input/output-bwaves-direct.json";

//     // string configPath = prefix + configDir + "direct.json";
//     // string tracePath = prefix + traceDir + "bwaves.out";
//     // string outputPath = prefix + outputDir + "output-bwaves-direct.json";

//     // run access test
//     unique_ptr<Cache> cachePtr = test(configPath, tracePath);
//     json j_output = cachePtr->toJson();
//     json j_trueOutput = parseJson(outputPath);

//     REQUIRE(j_output.at("main_memory_accesses") == j_trueOutput.at("main_memory_accesses"));
//     REQUIRE(j_output.at("caches").size() == j_trueOutput.at("caches").size());

//     for(size_t  i = 0; i < j_output.at("caches").size(); i++) {
//         REQUIRE(j_output.at("caches")[i].at("hits") == j_trueOutput.at("caches")[i].at("hits"));
//         REQUIRE(j_output.at("caches")[i].at("misses") == j_trueOutput.at("caches")[i].at("misses"));
//         REQUIRE(j_output.at("caches")[i].at("name") == j_trueOutput.at("caches")[i].at("name"));
//     }
// }
