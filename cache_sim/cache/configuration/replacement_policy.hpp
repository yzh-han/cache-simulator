/**
 * replacement_policy.hpp
 * 
 * Defines the cache replacement policies supported by the simulator.
 */

#pragma once

#include "utils/error.hpp"
#include <string>

/**
 * Cache replacement policies
 * 
 * Defines algorithms for selecting victim lines when a cache miss occurs:
 * - RoundRobin: Cyclical replacement
 * - LRU: Least Recently Used 
 * - LFU: Least Frequently Used
 * - NONE: For direct-mapped caches (no choice involved)
 */
enum class ReplacementPolicy {
    RoundRobin,
    LRU,
    LFU,
    NONE
};

/**
 * Converts string representation to ReplacementPolicy enum
 * Used when parsing configuration files
 * 
 * @throws Runtime error if the policy string is invalid
 */
inline ReplacementPolicy parseReplacementPolicy(const std::string& t_policy) {
    if (t_policy == "rr") return ReplacementPolicy::RoundRobin;
    if (t_policy == "lru") return ReplacementPolicy::LRU;
    if (t_policy == "lfu") return ReplacementPolicy::LFU;
    if (t_policy == "")return ReplacementPolicy::NONE;

    THROW_RUNTIME_ERROR("Invalid replacement policy: " + std::string(t_policy));
    return ReplacementPolicy::NONE; // Never executed, silences compiler warning
};