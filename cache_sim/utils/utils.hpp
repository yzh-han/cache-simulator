/**
 * utils.hpp
 *
 * Utility functions for the cache simulator.
 * Handles operations like file parsing and cache initialisation.
 */

#include "cache/Cache.hpp"
#include "utils/error.hpp"

#include <memory>
#include <string>
#include <nlohmann/json.hpp>
#include <fstream>

/**
 * Process a memory trace file through a cache hierarchy
 * Optimized for high-performance trace parsing with buffer
 *
 * @param cachePtr Pointer to the top-level cache
 * @param tracePath Path to the memory trace file
 * @return Updated cache pointer after processing the trace
 */
std::unique_ptr<Cache> run(
    std::unique_ptr<Cache> cachePtr,
    std::string tracePath
) {
    std::ifstream traceFile(tracePath);
    if (!traceFile.is_open()) {
        THROW_RUNTIME_ERROR("Cannot open trace file: " + tracePath);
    }

    // Optimize: Buffer for faster file reading
    constexpr size_t BUFFER_SIZE = 16 * 1024; // 1MB, 64 * 1024
    char buffer[BUFFER_SIZE];
    traceFile.rdbuf()->pubsetbuf(buffer, BUFFER_SIZE);
    
    // Optimize: Use binary mode and pre-allocate stream objects
    std::string line;
    line.reserve(50);  // Pre-allocate for typical line length

    while (std::getline(traceFile, line)) {
        if(line.empty()) { continue; }

        //Optimize: Manual parsing is faster than using istringstream
        char* pos = line.data();

        std::strtoull(pos, &pos, 16);       // pc
        while (*pos && std::isspace(*pos)) pos++;   // jump bland
        size_t addr = std::strtoull(pos, &pos, 16); // addr
        while (*pos && std::isspace(*pos)) pos++;   // jump bland
        pos++;  // rw
        while (*pos && std::isspace(*pos)) pos++;   // jump bland
        size_t size = std::strtoull(pos, nullptr, 10);  // size

        // Access cache with memory address and size
        cachePtr -> access(addr, size);
    }

    traceFile.close();
    return cachePtr;
}

/**
 * Parse a JSON configuration file
 * 
 * @param path Path to the JSON configuration file
 * @return Parsed JSON object
 */
nlohmann::json parseJson(const std::string& path) {
    nlohmann::json j;
    std::ifstream file{path};
    if (!file.is_open()) {
        THROW_RUNTIME_ERROR("Cannot open config file: " + path);
    }

    file >> j;

    file.close();
    return j;
}

/**
 * Create a cache object from a JSON configuration
 * 
 * @param cache JSON object containing cache configuration
 * @return Unique pointer to the created cache
 */
std::unique_ptr<Cache> parseCache(const nlohmann::json& cache) {

    std::string name = cache["name"];
    size_t size = cache["size"];
    size_t lineSize = cache["line_size"];
    std::string kind = cache["kind"];
    std::string policy = cache.value("replacement_policy", "");

    // Create the appropriate cache type based on kind and policy
    if (kind == "direct")
        return std::make_unique<CacheNone>(name, size, lineSize, kind);
    if (policy == "rr")
        return std::make_unique<CacheRR>(name, size, lineSize, kind);
    if (policy == "lru")
        return std::make_unique<CacheLRU>(name, size, lineSize, kind);
    if (policy == "lfu")
        return std::make_unique<CacheLFU>(name, size, lineSize, kind);

    THROW_RUNTIME_ERROR("Invalid cache configuration");
    return nullptr;
}


/**
 * Initialise a cache hierarchy from JSON configuration
 * 
 * Builds a multi-level cache hierarchy from back to front,
 * ensuring each cache has a reference to the next level.
 * 
 * @param j_config JSON configuration for the cache hierarchy
 * @return Unique pointer to the top-level cache
 */
std::unique_ptr<Cache> initializeCache(const nlohmann::json& j_config) {
    // Parse caches from back to front to correctly set next level references
    std::unique_ptr<Cache> currentCache = nullptr;  // Current level cache
    for (
        auto it = j_config.at("caches").rbegin();
        it != j_config.at("caches").rend();
        ++it
    ) {
        auto lastCache = move(currentCache);
        currentCache = parseCache(*it);
        currentCache->setNextLevelCache(std::move(lastCache));
    }

    return currentCache;
}