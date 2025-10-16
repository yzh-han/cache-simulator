/**
 * Cache.hpp - Main cache interface and implementation classes
 * 
 * This file defines the Cache abstract base class and derived implementations
 * for different cache types (direct-mapped, set-associative, fully-associative)
 * with various replacement policies (RR, LRU, LFU).
 * 
 * Design decisions:
 * - Used inheritance hierarchy to reuse common functionality while allowing
 *   specialized behavior for different cache types and replacement policies
 * - Static counters for tracking global metrics across cache hierarchy
 * - Virtual methods for replacement policy to enable polymorphic behavior
 */

#pragma once

#include "configuration/configuration.hpp"
#include "line/line.hpp"
#include <vector>
#include <memory>
#include <algorithm>
#include <chrono>
#include <nlohmann/json.hpp>

class Cache
{
public:
    // Static counters for tracking global access statistics
    static size_t totalAccessCount;      // Tracks total accesses
    static size_t mainMemoryAccessCount; // Tracks accesses to main memory

    // Per-cache statistics
    size_t m_hitCount{0};  // Number of cache hits in this cache
    size_t m_missCount{0}; // Number of cache misses in this cache

public:
    Configuration m_configuration;  // Configuration parameters for this cache
    std::vector<Line> m_lines;      // Storage for cache lines
    std::unique_ptr<Cache> m_nextLevelCache{nullptr}; // Next level cache

private:
    size_t m_lineMask;
    size_t m_offsetMask;
    size_t m_indexMask;
    size_t m_indexShift;
    size_t m_tagShift;

public:
    /**
     * Constructs a cache with specified parameters
     */
    Cache(const std::string& t_name,
          const size_t t_size,
          const size_t t_lineSize,
          const std::string& t_kind,
          const std::string& t_policy);

    virtual ~Cache() {};

    /**
     * Handles memory access, including accesses that span multiple cache lines
     * Uses recursion to handle cross-line boundaries
     */
    void access(size_t t_addr, size_t t_size);

    /**
     * Processes a single cache line access
     * Handles cache hit/miss logic and statistics tracking
     */
    const Line& accessLine(size_t t_addr);

    /**
     * Links to the next level cache in the hierarchy
     */
    void setNextLevelCache(std::unique_ptr<Cache> t_nextLevelCache);

    /**
     * Address translation methods - extract components from memory address
     * Uses bit manipulation for efficiency
     */
    size_t getTag(size_t t_addr) const;
    size_t getIndex(size_t t_addr) const;
    size_t getOffset(size_t t_addr) const;
    size_t getAddrAccessLineStart(size_t t_addr) const;

public:
    /**
     * Virtual methods for cache replacement policies
     * To be implemented by specific cache types
     */
    virtual Line &getVictimLine(size_t t_addrAccessLine) = 0;
    virtual void updateLineHit(Line &line) {};
    virtual void updateLineMiss(Line &line, size_t tag)
    {
        line.valid = true;
        line.tag = tag;
    };

public:
    /**
     * Generates JSON output with cache statistics for all levels
     */
    nlohmann::json toJson()
    {
        nlohmann::json j_statics = nlohmann::json::object();
        Cache* cachePtr = this;

        while (cachePtr)
        {
            nlohmann::json j = nlohmann::json::object();
            j["hits"] = cachePtr->m_hitCount;
            j["misses"] = cachePtr->m_missCount;
            j["name"] = cachePtr->m_configuration.name;
            j_statics["caches"].push_back(j);
            cachePtr = cachePtr->m_nextLevelCache.get();
        }

        j_statics["main_memory_accesses"] = mainMemoryAccessCount;
        // j_statics["totalAccess"] = totalAccessCount;

        return j_statics;
    }
};

//  Optimize: using inline to these frequently called methods

inline size_t Cache::getTag(size_t t_addr) const {
    return t_addr >> m_tagShift;
}

inline size_t Cache::getIndex(size_t t_addr) const {
    return (t_addr >> m_indexShift) 
           & ((static_cast<size_t>(1) << m_configuration.indexBits) - 1);
}

inline size_t Cache::getOffset(size_t t_addr) const {
    return t_addr & m_offsetMask;
}

inline size_t Cache::getAddrAccessLineStart(size_t t_addr) const {
    return t_addr & m_lineMask;
}


/**
 * Direct-mapped cache implementation
 * Each memory address maps to exactly one cache line
 */
class CacheNone : public Cache
{
public:
    CacheNone(const std::string& t_name,
              const size_t t_size,
              const size_t t_lineSize,
              const std::string& t_kind
    ) : Cache(t_name, t_size, t_lineSize, t_kind, "")
    {
    }

    ~CacheNone() override
    {
    }

    /**
     * For direct-mapped cache, victim line is determined solely by address
     */
    Line& getVictimLine(size_t t_addrAccessLine) override
    {
        // Replace bounds-checked .at() with faster [] operator
        return m_lines[getIndex(t_addrAccessLine)];
    }
};

/**
 * Round-Robin replacement policy implementation
 * Replaces cache lines in a circular sequence within each set
 */
class CacheRR : public Cache
{
public:
    std::vector<size_t> m_nextVictimIndexes;    // Next victim index per set
public:
    CacheRR(const std::string& t_name,
            const size_t t_size,
            const size_t t_lineSize,
            const std::string& t_kind
    ) : Cache(t_name, t_size, t_lineSize, t_kind, "rr"),
        m_nextVictimIndexes(m_configuration.setNum, 0)
    {
    }

    /**
     * Selects victim lines in round-robin fashion within each set
     */
    Line& getVictimLine(size_t t_addrAccessLine) override
    {
        // get the victim line, victimIndex = setIndex * setSize + nextVictimIndex
        size_t setIndex = getIndex(t_addrAccessLine);
        size_t setSize = m_configuration.setSize;
        size_t& nextVictimIndex = m_nextVictimIndexes.at(setIndex);
        size_t victimIndex = setIndex * setSize + nextVictimIndex;

        // get the victim line
        Line &victimLine = m_lines.at(victimIndex);
        
        // Advance to next position for next replacement
        nextVictimIndex = (nextVictimIndex + 1) % setSize;

        return victimLine;
    }
};

/**
 * Least Recently Used (LRU) replacement policy
 * Replaces the cache line that has not been accessed for the longest time
 */
class CacheLRU : public Cache
{
public:
    CacheLRU(const std::string& t_name,
            const size_t t_size,
            const size_t t_lineSize,
            const std::string& t_kind
    ) : Cache(t_name, t_size, t_lineSize, t_kind, "lru") {}

    ~CacheLRU() override {}

    /**
     * Updates timestamp on cache hit for LRU tracking
     */
    void updateLineHit(Line& line) override {
        line.lastUsedTime = std::chrono::steady_clock::now();
    }

    /**
     * Updates line data and timestamp on cache miss
     */
    void updateLineMiss(Line& line, size_t tag) override {
        line.valid = true;
        line.tag = tag;
        line.lastUsedTime = std::chrono::steady_clock::now();
    }

    /**
     * Selects the least recently used line in the set as victim
     * Prioritises invalid lines if available
     */
    Line& getVictimLine(size_t t_addrAccessLine) override
    {
        size_t setIndex = getIndex(t_addrAccessLine);
        size_t lineIndexBase = setIndex * m_configuration.setSize;
        
        // First check for invalid lines - short circuit if found
        for (size_t i = 0; i < m_configuration.setSize; i++) {
            Line& line = m_lines[lineIndexBase + i];
            if (!line.valid) {
                return line;
            }
        }
        
        // Find LRU line if all are valid
        Line* victimLine = &m_lines[lineIndexBase];
        auto oldestTime = victimLine->lastUsedTime;
        
        for (size_t i = 1; i < m_configuration.setSize; i++) {
            Line& currentLine = m_lines[lineIndexBase + i];
            if (currentLine.lastUsedTime < oldestTime) {
                oldestTime = currentLine.lastUsedTime;
                victimLine = &currentLine;
            }
        }
        
        return *victimLine;
    }
};

/**
 * Least Frequently Used (LFU) replacement policy
 * Replaces the cache line with the lowest access frequency
 */
class CacheLFU : public Cache
{
public:
    CacheLFU(const std::string& t_name,
            const size_t t_size,
            const size_t t_lineSize,
            const std::string& t_kind
    ) : Cache(t_name, t_size, t_lineSize, t_kind, "lfu") {}

    ~CacheLFU() override {}

    /**
     * Increments access frequency counter on cache hit
     */
    void updateLineHit(Line& line) override {
        line.frequency++;
    }

    /**
     * Initialises frequency counter on cache miss
     */
    void updateLineMiss(Line& line, size_t tag) override {
        line.valid = true;
        line.tag = tag;
        line.frequency = 1;
        // line.lastUsedTime = std::chrono::steady_clock::now();
    }

    /**
     * Selects the least frequently used line in the set as victim
     * Prioritises invalid lines if available
     */
    Line& getVictimLine(size_t t_addrAccessLine) override {
        size_t setIndex = getIndex(t_addrAccessLine);
        size_t setSize = m_configuration.setSize;

        size_t lineIndexToSearch = setIndex * setSize;

        auto victimIt = m_lines.begin() + lineIndexToSearch;
        if (!victimIt->valid) { return *victimIt; }

        for (size_t i = 1; i < setSize; i++) {
            auto currentIt = m_lines.begin() + lineIndexToSearch + i;
            if (!currentIt->valid) {
                victimIt = currentIt;
                break;
            }
            else if (currentIt->frequency < victimIt->frequency) {
                victimIt = currentIt;
            }
        }
        return *victimIt;
    }
};



