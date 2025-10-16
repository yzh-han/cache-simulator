/**
 * cache_kind.hpp
 * 
 * Defines the types of cache organisation supported by the simulator.
 */

#pragma once

#include "utils/error.hpp"

/**
 * Cache organisation types
 * 
 * Defines different levels of associativity for caches:
 * - Direct: One-way (direct mapped)
 * - Full: Fully associative
 * - N-way: Set associative with N ways per set (2, 4, or 8)
 */
enum class CacheKind {
    Direct,
    Full,
    TwoWay,
    FourWay,
    EightWay
};

/**
 * Converts string representation to CacheKind enum
 * Used when parsing configuration files
 * 
 * @throws Runtime error if the kind string is invalid
 */
inline CacheKind parseCacheKind(const std::string& t_kind){
    if (t_kind == "direct") return CacheKind::Direct;
    if (t_kind == "full") return CacheKind::Full;
    if (t_kind == "2way") return CacheKind::TwoWay;
    if (t_kind == "4way") return CacheKind::FourWay;
    if (t_kind == "8way") return CacheKind::EightWay;

    THROW_RUNTIME_ERROR("Invalid cache kind: " + t_kind);
    return CacheKind::Direct;   // Never executed, silences compiler warning
}