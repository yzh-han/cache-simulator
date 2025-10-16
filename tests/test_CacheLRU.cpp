#include "cache/Cache.hpp"

#include <catch2/catch_amalgamated.hpp>
#include <memory>
#include <thread>
#include <chrono>

// 测试 CacheLRU 的 victim 选择：选择 lastUsedTime 最早的行
TEST_CASE("CacheLRU: Victim Selection", "[CacheLRU]") {
    // 创建 2-way 缓存，假设总大小 128 字节、行大小 64 字节
    std::unique_ptr<CacheLRU> cache = std::make_unique<CacheLRU>("L1", 128, 64, "2way");
    // 假设 m_configuration.setSize 已设置为 2，且只有一个集合（setIndex == 0）
    // 确保集合内两行均有效
    cache->m_lines[0].valid = true;
    cache->m_lines[1].valid = true;
    // 分别设置不同的 lastUsedTime：行0比行1更早被使用
    auto now = std::chrono::steady_clock::now();
    cache->m_lines[0].lastUsedTime = now - std::chrono::milliseconds(100);
    cache->m_lines[1].lastUsedTime = now - std::chrono::milliseconds(50);
    
    // 对于 setIndex 为 0（例如地址 0），应选择 lastUsedTime 较早的行 0 作为 victim
    size_t testAddr = 0;
    Line &victim = cache->getVictimLine(testAddr);
    REQUIRE(&victim == &cache->m_lines[0]);
}

// 测试 CacheLRU 在命中时是否更新 lastUsedTime
TEST_CASE("CacheLRU: updateLineHit", "[CacheLRU]") {
    std::unique_ptr<CacheLRU> cache = std::make_unique<CacheLRU>("L1", 128, 64, "2way");
    Line line;
    line.valid = true;
    // 设置一个较早的时间
    line.lastUsedTime = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    auto oldTime = line.lastUsedTime;
    // 稍微等待一下，确保时间变化
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    cache->updateLineHit(line);
    auto newTime = line.lastUsedTime;
    REQUIRE(newTime > oldTime);
}
