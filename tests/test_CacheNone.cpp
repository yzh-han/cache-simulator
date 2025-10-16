#include <catch2/catch_amalgamated.hpp>
#include "cache/Cache.hpp"

class CacheTestFixture {
public:
    CacheTestFixture() {
        Cache::mainMemoryAccessCount = 0;  // Reset before each test
    }
};

TEST_CASE_METHOD(CacheTestFixture, "CacheNone Construction Tests", "[cache][none]") {
    SECTION("Basic construction") {
        REQUIRE_NOTHROW(CacheNone("L1", 1024, 64, "direct"));
    }

    SECTION("Construction with various sizes") {
        SECTION("Minimum valid configuration") {
            REQUIRE_NOTHROW(CacheNone("L1", 64, 64, "direct"));
        }

        SECTION("Typical L1 cache size") {
            REQUIRE_NOTHROW(CacheNone("L1", 32768, 64, "direct"));
        }

        SECTION("Large cache") {
            REQUIRE_NOTHROW(CacheNone("L1", 1048576, 64, "direct"));
        }
    }
    // ... 其他构造测试保持不变
}

TEST_CASE_METHOD(CacheTestFixture, "CacheNone Single Level Access Tests", "[cache][none]") {
    CacheNone cache("L1", 256, 64, "direct");

    SECTION("Single address access") {
        cache.access(0x100, 4);
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(Cache::mainMemoryAccessCount == 1);

        cache.access(0x100, 4);
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 1);
        REQUIRE(Cache::mainMemoryAccessCount == 1);  // 没有新的主存访问
    }
    // ... 其他访问测试类似修改
}

TEST_CASE_METHOD(CacheTestFixture, "CacheNone Cross-Line Access Tests", "[cache][none]") {
    CacheNone cache("L1", 256, 64, "direct");

    SECTION("Access crossing cache line boundary") {
        cache.access(0x03C, 8);
        REQUIRE(cache.m_missCount == 2);
        REQUIRE(Cache::mainMemoryAccessCount == 2);

        cache.access(0x03C, 8);
        REQUIRE(cache.m_missCount == 2);
        REQUIRE(cache.m_hitCount == 2);
        REQUIRE(Cache::mainMemoryAccessCount == 2);
    }
    // ... 其他跨行测试类似修改
}

TEST_CASE_METHOD(CacheTestFixture, "CacheNone Main Memory Access Tests", "[cache][none]") {
    CacheNone cache("L1", 256, 64, "direct");
    
    SECTION("First access generates one main memory access") {
        cache.access(0x100, 4);
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }

    SECTION("Hit does not generate main memory access") {
        cache.access(0x100, 4); // miss
        REQUIRE(Cache::mainMemoryAccessCount == 1);
        cache.access(0x100, 4); // hit
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }

    SECTION("Cross-line access generates multiple main memory accesses") {
        cache.access(0x03C, 8); // crosses line boundary
        REQUIRE(Cache::mainMemoryAccessCount == 2);
    }
}

TEST_CASE_METHOD(CacheTestFixture, "CacheNone Edge Cases", "[cache][none]") {
    CacheNone cache("L1", 256, 64, "direct");

    SECTION("Zero-size access") {
        REQUIRE_NOTHROW(cache.access(0x100, 0));
        REQUIRE(cache.m_missCount == 0);
        REQUIRE(cache.m_hitCount == 0);
        REQUIRE(Cache::mainMemoryAccessCount == 0);
    }

    SECTION("Full line size access") {
        cache.access(0x100, 64);
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }

    SECTION("Access at cache size boundary") {
        cache.access(0x0FC, 8); // crosses from last to first line
        REQUIRE(cache.m_missCount == 2);
        REQUIRE(Cache::mainMemoryAccessCount == 2);
    }

    SECTION("Maximum address access") {
        REQUIRE_NOTHROW(cache.access(0xFFFFFFFFFFFFFFFF, 1));
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(Cache::mainMemoryAccessCount == 1);
    }
}