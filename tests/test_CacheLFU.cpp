#include "cache/Cache.hpp"

#include <catch2/catch_amalgamated.hpp>
#include <memory>
#include <thread>
#include <chrono>


// 测试 CacheLFU 的 victim 选择：选择 frequency 最低的行
TEST_CASE("CacheLFU: Victim Selection", "[CacheLFU]") {
    std::unique_ptr<CacheLFU> cache = std::make_unique<CacheLFU>("L1", 128, 64, "2way");
    // 假设只有一个集合，集合内两行均有效
    cache->m_lines[0].valid = true;
    cache->m_lines[1].valid = true;
    // 分别设置不同的访问计数
    cache->m_lines[0].frequency = 5;
    cache->m_lines[1].frequency = 3;
    
    size_t testAddr = 0;
    Line &victim = cache->getVictimLine(testAddr);
    // LFU 应该选择 frequency 较低的行，即行 1
    REQUIRE(&victim == &cache->m_lines[1]);
}

// 测试 CacheLFU 在命中时是否正确增加 frequency
TEST_CASE("CacheLFU: updateLineHit", "[CacheLFU]") {
    std::unique_ptr<CacheLFU> cache = std::make_unique<CacheLFU>("L1", 128, 64, "2way");
    Line line;
    line.valid = true;
    line.frequency = 2;
    cache->updateLineHit(line);
    REQUIRE(line.frequency == 3);
}

// 测试 CacheLFU 在未命中时是否重置 frequency
TEST_CASE("CacheLFU: updateLineMiss", "[CacheLFU]") {
    std::unique_ptr<CacheLFU> cache = std::make_unique<CacheLFU>("L1", 128, 64, "2way");
    Line line;
    // 模拟未命中时，line 可能尚未有效
    line.valid = false;
    line.frequency = 100; // 之前使用次数很高
    size_t tag = 42;
    cache->updateLineMiss(line, tag);
    REQUIRE(line.valid == true);
    REQUIRE(line.tag == tag);
    // 重置为 1 表示首次访问
    REQUIRE(line.frequency == 1);
}
