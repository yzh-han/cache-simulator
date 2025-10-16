/**
 * configuration.hpp
 * 
 * Defines the cache configuration structure and related calculations.
 * Handles parameters like cache size, line size, and associativity.
 */

#pragma once

#include "cache_kind.hpp"
#include "replacement_policy.hpp"
#include <string>
#include <cmath>


/**
 * Cache configuration structure
 * 
 * Stores and calculates all parameters needed for cache operation:
 * - Basic parameters (name, size, line size)
 * - Derived values (number of sets, ways per set)
 * - Address translation values (bits for tag, index, offset)
 */
struct Configuration
{
    // Basic parameters
    std::string name{};     // Cache name (e.g., "L1", "L2")
    size_t size{0};         // Total cache size in bytes
    size_t lineSize{0};     // Size of each cache line in bytes
    size_t lineNum{0};      // Total number of cache lines (size / lineSize)
    CacheKind kind{CacheKind::Direct};  // Cache type
    ReplacementPolicy policy{ReplacementPolicy::NONE};  // Replacement policy

    // Derived cache organisation
    size_t setNum{0};       // Number of sets in the cache
    size_t setSize{0};      // Number of ways per set (associativity)

    // Address bits allocation
    size_t offsetBits{0};   // Number of bits for offset (within line
    size_t indexBits{0};    // Number of bits for set index
    size_t tagBits{0};      // Number of bits for tag

    /**
     * Initialises a configuration with specified parameters
     * Validates input and calculates derived values
     */
    inline explicit Configuration(
        const std::string& t_name,
        const size_t t_size,
        const size_t t_lineSize,
        const std::string& t_kind,
        const std::string& t_policy
    ) : name{t_name}, 
        size{t_size},
        lineSize{t_lineSize},
        kind{parseCacheKind(t_kind)},
        policy{parseReplacementPolicy(t_policy)}
    {
        validateBasicParams();

        calculateDerivedValues();

        validateSetAndWay();
        validateAddressBits();
    }

    /**
     * Calculates all derived parameters based on basic inputs
     * Sets organisation values and address bit allocations
     * 
     * @note Computes setNum, setSize, offsetBits, indexBits, and tagBits
     *       based on cache configuration parameters
     */
    inline void calculateDerivedValues()
    {
        lineNum = size / lineSize;
        
        // Set organisation based on cache kind
        switch (kind)
        {
        case CacheKind::Direct:
            setNum = lineNum;
            setSize = 1;
            break;
        case CacheKind::TwoWay:
            setNum = lineNum / 2;
            setSize = 2;
            break;
        case CacheKind::FourWay:
            setNum = lineNum / 4;
            setSize = 4;
            break;
        case CacheKind::EightWay:
            setNum = lineNum / 8;
            setSize = 8;
            break;
        case CacheKind::Full:
            setNum = 1;
            setSize = lineNum;
            break;
        default:
            break;
        }

        // Calculate address bit allocations
        offsetBits = static_cast<size_t>(log2(lineSize));
        indexBits = static_cast<size_t>(log2(setNum)); // 组数
        tagBits = 64 - (offsetBits + indexBits);
    }


    // Validation methods
    void validateBasicParams() const;
    void validateSetAndWay() const;
    void validateAddressBits() const;
};
