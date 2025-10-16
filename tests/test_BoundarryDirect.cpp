#include <catch2/catch_amalgamated.hpp>
#include "cache/Cache.hpp"

class CacheTestFixture {
public:
    CacheTestFixture() {
        Cache::mainMemoryAccessCount = 0;
        Cache::totalAccessCount = 0;
    }
};

TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Single Line Access", "[cache][direct][boundary]") {
    // 创建一个缓存：256字节，64字节行大小 = 4行
    CacheNone cache("test", 256, 64, "direct");

    SECTION("Single line access") {
        // 第一次访问第一行内的数据
        cache.access(20, 8);    // 在第一行(0-63)内
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 0);
        
        // 同一行内的不同位置
        cache.access(40, 8);    // 还在第一行内
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 1);
    }

    SECTION("Access starting at line boundary") {
        cache.access(64, 8);    // 第二行起始处
        REQUIRE(cache.m_missCount == 1);
        
        cache.access(64, 16);   // 同一行，不同大小
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 1);
    }
}

TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Cross Line Access", "[cache][direct][boundary]") {
    CacheNone cache("test", 256, 64, "direct");

    SECTION("Access crossing two lines") {
        // 跨越第一行和第二行
        cache.access(60, 8);    // 60-67
        REQUIRE(cache.m_missCount == 2);  // 需要读取两行
        REQUIRE(cache.m_hitCount == 0);

        // 访问第二行的数据，应该是hit
        cache.access(65, 4);    // 在刚才读入的第二行内
        REQUIRE(cache.m_missCount == 2);  // miss数不变
        REQUIRE(cache.m_hitCount == 1);   // 应该hit
    }

    SECTION("Sequential access pattern") {
        cache.access(60, 8);    // 跨越两行：60-67
        REQUIRE(cache.m_missCount == 2);
        
        cache.access(120, 8);   // 新的一行
        REQUIRE(cache.m_hitCount == 1);
        REQUIRE(cache.m_missCount == 2);
    }
}

TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Complex Access Patterns", "[cache][direct][boundary]") {
    CacheNone cache("test", 256, 64, "direct");

    SECTION("Access with varying sizes") {
        // 第一次访问
        cache.access(0, 20);     // 在第一行内
        REQUIRE(cache.m_missCount == 1);
        
        // 第二次访问，跨越两行
        cache.access(60, 20);    // 跨越第一行和第二行
        REQUIRE(cache.m_missCount == 2);  // 需要载入第二行
        
        // 第三次访问，包含已缓存的行
        cache.access(120, 140);  // 从120开始，跨越多行
        // 120在64-127行内，应该是hit
        REQUIRE(cache.m_hitCount == 2);
        // 需要载入新的行
        REQUIRE(cache.m_missCount == 5);
    }
}

TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Edge Cases", "[cache][direct][boundary]") {
    CacheNone cache("test", 256, 64, "direct");

    SECTION("Zero size access") {
        cache.access(0, 0);
        REQUIRE(cache.m_missCount == 0);
        REQUIRE(cache.m_hitCount == 0);
    }

    SECTION("Exact line size access") {
        // 正好访问一个完整的行
        cache.access(64, 64);   // 第二行
        REQUIRE(cache.m_missCount == 1);
        
        // 再次访问同一行的部分内容
        cache.access(100, 8);   // 在64-127内
        REQUIRE(cache.m_missCount == 1);
        REQUIRE(cache.m_hitCount == 1);
    }

    SECTION("Access near line boundaries") {
        // 访问接近行边界的数据
        cache.access(62, 4);    // 跨越第一行和第二行
        REQUIRE(cache.m_missCount == 2);
        
        // 访问刚才读入的第二行数据
        cache.access(64, 4);    // 在第二行起始处
        REQUIRE(cache.m_missCount == 2);
        REQUIRE(cache.m_hitCount == 1);
    }
}

TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Multiple Line Access Pattern", "[cache][direct][boundary]") {
    CacheNone cache("test", 256, 64, "direct");

    SECTION("Large sequential access") {
        // 先访问一大块数据
        cache.access(60, 140);  // 从60开始，跨越多行
        size_t initial_misses = cache.m_missCount;
        
        // 然后访问其中的某一部分
        cache.access(120, 8);   // 这部分数据应该已经在缓存中
        REQUIRE(cache.m_missCount == initial_misses);
        REQUIRE(cache.m_hitCount == 1);
    }

    SECTION("Repeated cross-line access") {
        // 第一次跨行访问
        cache.access(60, 8);    // 跨越第一行和第二行
        REQUIRE(cache.m_missCount == 2);
        
        // 第二次访问相同位置
        cache.access(60, 8);
        REQUIRE(cache.m_missCount == 2);
        REQUIRE(cache.m_hitCount == 2);  // 两行都应该hit
    }
}


TEST_CASE_METHOD(CacheTestFixture, "Direct Mapped Cache Large Size Access", "[cache][direct][large]") {
    // 创建一个缓存：1024字节，64字节行大小 = 16行
    CacheNone cache("test", 1024, 64, "direct");

    SECTION("Large size crossing multiple lines") {
        // 340字节访问，从0开始
        // 应该跨越6个完整的缓存行：340/64 向上取整 = 6
        cache.access(0, 340);
        REQUIRE(cache.m_missCount == 6);
        REQUIRE(cache.m_hitCount == 0);
        
        // 再次访问其中的一部分
        cache.access(100, 64);  // 应该在已缓存的范围内
        REQUIRE(cache.m_missCount == 6);
        REQUIRE(cache.m_hitCount == 2);
    }

    SECTION("Large size with offset") {
        // 从非对齐地址开始的大尺寸访问
        cache.access(30, 340);  // 从30开始，340字节
        // 会覆盖：
        // - 第一行：30-63
        // - 第二到第六行：完整行
        // - 第七行：部分
        REQUIRE(cache.m_missCount == 6);
        
        // 访问刚才读入的数据
        cache.access(64, 128);  // 访问中间的两行
        REQUIRE(cache.m_missCount == 6);
        REQUIRE(cache.m_hitCount == 2);  // 两行都应该hit
    }

    SECTION("Multiple large accesses") {
        // 第一次大尺寸访问
        cache.access(0, 340);   // 6行
        size_t first_misses = cache.m_missCount;
        
        // 第二次大尺寸访问，部分重叠
        cache.access(256, 340); // 从第5行开始，再6行
        // 应该有一些新的miss，但也有一些hit
        REQUIRE(cache.m_missCount > first_misses);
        REQUIRE(cache.m_hitCount > 0);
    }

    SECTION("Large size exactly on line boundaries") {
        // 384 = 64 * 6，正好6个缓存行
        cache.access(0, 384);
        REQUIRE(cache.m_missCount == 6);
        
        // 再次访问中间部分
        cache.access(128, 128); // 访问第3和第4行
        REQUIRE(cache.m_missCount == 6);
        REQUIRE(cache.m_hitCount == 2);
    }

    SECTION("Very large access exceeding cache size") {
        // 访问超过缓存大小的数据
        cache.access(0, 2048);  // 缓存只有1024字节
        size_t total_lines = (2048 + 63) / 64;  // 向上取整到行大小
        REQUIRE(cache.m_missCount == total_lines);
        
        // 再次访问开始部分
        cache.access(0, 64);    // 第一行
        REQUIRE(cache.m_missCount == total_lines + 1);
        REQUIRE(cache.m_hitCount == 0);
    }


    SECTION("Mixed small and large accesses") {
        // 先进行一次大访问
        cache.access(0, 340);     // 6行
        size_t initial_misses = cache.m_missCount;
        
        // 然后进行一些小访问
        cache.access(50, 10);     // 在第一行内
        cache.access(200, 20);    // 在已缓存的范围内
        cache.access(400, 30);    // 超出已缓存的范围
        
        REQUIRE(cache.m_missCount > initial_misses);  // 应该有新的miss
        REQUIRE(cache.m_hitCount > 0);                // 应该有一些hit
    }
}