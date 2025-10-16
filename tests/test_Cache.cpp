#include <catch2/catch_amalgamated.hpp>
#include <memory>
#include "cache/Cache.hpp"

using namespace std;

// 假设 Cache 类提供以下接口用于测试
// size_t getHitCount() const;
// size_t getMissCount() const;
// size_t getMainMemoryAccessCount() const;

TEST_CASE("Cache: Utility Functions", "[CacheRR]") {
    // 创建一个 2-way 缓存，大小 1024 字节，行大小 64 字节
    std::unique_ptr<Cache> cache = std::make_unique<CacheRR>("L1", 1024, 64, "2way");
    const Configuration& config = cache->m_configuration;
    // 对于 2-way：假设 config.setSize == 2，
    // 总行数 = 1024/64 = 16, 组数 = 16 / 2 = 8, 则：
    // offsetBits = log2(64) = 6, indexBits = log2(8) = 3
    INFO("offsetBits = " << config.offsetBits << ", indexBits = " << config.indexBits);
    
    size_t addr = 1000; // 任选一个地址
    size_t expectedOffset = addr & (64 - 1);
    size_t expectedLineStart = addr & ~(64 - 1);
    size_t expectedTag = addr >> (config.offsetBits + config.indexBits); // addr >> 9
    size_t expectedIndex = (addr >> config.offsetBits) & ((1UL << config.indexBits) - 1);
    
    SECTION("getOffset") {
        REQUIRE(cache->getOffset(addr) == expectedOffset);
    }
    SECTION("getAddrAccessLineStart") {
        REQUIRE(cache->getAddrAccessLineStart(addr) == expectedLineStart);
    }
    SECTION("getTag") {
        REQUIRE(cache->getTag(addr) == expectedTag);
    }
    SECTION("getIndex") {
        REQUIRE(cache->getIndex(addr) == expectedIndex);
    }
}

TEST_CASE("Cache: accessLine, hit and miss", "[Cache]") {
    std::unique_ptr<Cache> cache = std::make_unique<CacheRR>("L1", 1024, 64, "2way");
    
    // 选择一个地址
    size_t addr = 128; // 128是64的整数倍，方便对齐
    size_t missBefore = cache->m_missCount;
    size_t totalBefore = Cache::totalAccessCount;
    
    // 首次访问：应为 miss
    const Line& line1 = cache->accessLine(addr);
    REQUIRE(line1.valid == true);
    REQUIRE(cache->m_missCount == missBefore + 1);
    REQUIRE(Cache::totalAccessCount == totalBefore + 1);
    
    // 第二次访问同一地址：应命中
    size_t hitBefore = cache->m_hitCount;
    const Line& line2 = cache->accessLine(addr);
    REQUIRE(line2.valid == true);
    REQUIRE(cache->m_hitCount == hitBefore + 1);
}

TEST_CASE("Cache: access spanning multiple lines", "[Cache]") {
    std::unique_ptr<Cache> cache = std::make_unique<CacheRR>("L1", 1024, 64, "2way");
    
    // 选取一个地址，保证访问跨越当前行和下一行
    size_t addr = 60;  // 60 接近行尾（行大小64）
    size_t size = 10;  // 跨越两个缓存行
    size_t totalBefore = Cache::totalAccessCount;
    
    cache->access(addr, size);
    
    // 理论上应至少访问两行
    REQUIRE(Cache::totalAccessCount >= totalBefore + 2);
}

TEST_CASE("Cache: setNextLevelCache", "[Cache]") {
    // 创建两个缓存对象：L1 和 L2
    auto l1 = std::make_unique<CacheRR>("L1", 1024, 64, "direct");
    auto l2 = std::make_unique<CacheRR>("L2", 2048, 128, "direct");
    
    // 将 L2 设置为 L1 的下一层缓存
    l1->setNextLevelCache(std::move(l2));
    
    // 选取一个地址，首次访问 L1 时会因未命中而调用下一层
    size_t addr = 16;
    
    // 调用 accessLine，内部应先尝试 L2，再访问主存（如果 L2 未命中）
    l1->accessLine(addr);

    size_t mainMemBefore = Cache::mainMemoryAccessCount;

    l1->accessLine(addr + 64);
    
    // 如果 L2 返回了有效数据，则不应访问主存
    // 这里简单测试一下：若 m_nextLevelCache 存在，则主内存访问计数应保持不变
    REQUIRE(Cache::mainMemoryAccessCount == mainMemBefore);
}

