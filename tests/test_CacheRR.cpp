#include "cache/Cache.hpp"

#include <catch2/catch_amalgamated.hpp>
#include <memory>

TEST_CASE("CacheRR Basic Operations", "[cache][rr]") {
    Cache::mainMemoryAccessCount = 0;  
    SECTION("Construction with different configurations") {
        REQUIRE_NOTHROW(CacheRR("L1", 1024, 64, "direct"));
        REQUIRE_NOTHROW(CacheRR("L1", 1024, 64, "2way"));
        REQUIRE_NOTHROW(CacheRR("L1", 1024, 64, "4way"));
        REQUIRE_NOTHROW(CacheRR("L1", 1024, 64, "8way"));
        REQUIRE_NOTHROW(CacheRR("L1", 1024, 64, "full"));
    }

    SECTION("Configuration verification") {
        CacheRR cache("L1", 1024, 64, "2way");
        REQUIRE(cache.m_configuration.policy == ReplacementPolicy::RoundRobin);
        REQUIRE(cache.m_configuration.setSize == 2);
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(cache.m_missCount == 0);
    }
}

TEST_CASE("CacheRR Single Level Cache Operations", "[cache][rr]") {
    Cache::mainMemoryAccessCount = 0;  
    // Cache configuration:
    // - 128 bytes total size
    // - 32 bytes line size
    // - 2-way set associative
    // = 4 cache lines total, 2 sets with 2 lines each
    CacheRR cache("test", 128, 32, "2way");

    SECTION("Initial cache access") {
        cache.access(0x0, 4);  // First access to set 0
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }

    SECTION("Repeated access to same address") {
        cache.access(0x0, 4);  // First access - miss
        cache.access(0x0, 4);  // Second access - hit
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 1);
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }

    SECTION("Round-robin replacement within a set") {
        // First way
        cache.access(0x0, 4);   // miss, set 0, way 0
        // Second way
        cache.access(0x40, 4);  // miss, set 0, way 1
        // Third access should replace first way
        cache.access(0x80, 4);  // miss, set 0, replaces way 0
        // Fourth access should replace second way
        cache.access(0xC0, 4);  // miss, set 0, replaces way 1

        // Now accessing the first address again should miss
        cache.access(0x0, 4);   // miss, was replaced

        REQUIRE(cache.m_missCount == 5);
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(Cache::mainMemoryAccessCount == 5);
    }
}

TEST_CASE("CacheRR Multi-Level Cache Operations", "[cache][rr]") {
    Cache::mainMemoryAccessCount = 0;  

    auto l2_cache = std::make_unique<CacheRR>("L2", 256, 32, "2way");
    CacheRR l1_cache("L1", 128, 32, "2way");
    l1_cache.setNextLevelCache(std::move(l2_cache));

    SECTION("Access propagation") {
        l1_cache.access(0x0, 4);     // L1 miss, L2 miss
        l1_cache.access(0x0, 4);     // L1 hit
        l1_cache.access(0x40, 4);    // L1 miss, L2 miss
        
        REQUIRE(l1_cache.m_missCount == 2);
        REQUIRE(l1_cache.m_hitCount == 1);
        REQUIRE(l1_cache.m_nextLevelCache -> m_missCount == 2);
        REQUIRE(l1_cache.m_nextLevelCache -> m_hitCount == 0);
        REQUIRE(Cache::mainMemoryAccessCount == 2);
    }
}

TEST_CASE("CacheRR Edge Cases", "[cache][rr]") {
    Cache::mainMemoryAccessCount = 0;  

    CacheRR cache("test", 128, 32, "2way");

    SECTION("Cross-line access") {
        // Access spanning two cache lines
        cache.access(0x1E, 4);  // spans 0x1E-0x21
        REQUIRE(cache.m_missCount == 2);  // Should count as 2 misses
        REQUIRE(Cache::mainMemoryAccessCount == 2);

        // Access the same lines again
        cache.access(0x1E, 4);
        REQUIRE(cache.m_missCount == 2);  // No new misses
        REQUIRE(cache.m_hitCount == 2);   // Two hits
    }

    SECTION("Zero-size access") {
        REQUIRE_NOTHROW(cache.access(0x0, 0));
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(cache.m_missCount == 0);
    }

    SECTION("Multiple sets") {
        // Access first set
        cache.access(0x0, 4);   // set 0, way 0
        cache.access(0x40, 4);  // set 0, way 1
        
        // Access second set
        cache.access(0x20, 4);  // set 1, way 0
        cache.access(0x60, 4);  // set 1, way 1

        // Both sets should be full now
        REQUIRE(cache.m_missCount == 4);
        
        // Access first addresses in each set again
        cache.access(0x0, 4);   // set 0, way 0 - hit
        cache.access(0x20, 4);  // set 1, way 0 - hit
        
        REQUIRE(cache.m_hitCount == 2);
    }
}