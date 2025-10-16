/**
 * configuration.cpp
 * 
 * Implementation of the cache configuration validation methods.
 * Ensures that the cache parameters are valid and consistent.
 */

#include "configuration.hpp"
#include "utils/error.hpp"
#include <iostream>
#include <string>


/**
 * Checks if a value is a power of two
 * Required for many cache parameters
 */
bool isPowerOfTwo(size_t value)
{
    return value && !(value & (value - 1));
}

/**
 * Validates basic cache parameters
 * - Cache and line sizes must be powers of 2
 * - Cache size must be larger than line size
 * - Line size cannot be zero
 */
void Configuration::validateBasicParams() const
{
    if (!isPowerOfTwo(size))
    {
        THROW_RUNTIME_ERROR(
            "Cache size must be a power of 2: " + std::to_string(size)
        );
    }
    if (!isPowerOfTwo(lineSize))
    {
        THROW_RUNTIME_ERROR(
            "Cache line size must be a power of 2: " + std::to_string(lineSize)
        );
    }
    if (size < lineSize)
    {
        THROW_RUNTIME_ERROR("Cache size must be larger than line size");
    }
    if (lineSize == 0)
    {
        THROW_RUNTIME_ERROR("Cache line size cannot be zero");
    }
}

/**
 * Validates set and way organisation
 * Ensures sufficient lines for the chosen associativity
 */
void Configuration::validateSetAndWay() const
{
    size_t totalLines = size / lineSize;

    switch (kind)
    {
    case CacheKind::Direct:
        if (totalLines < 1)
        {
            THROW_RUNTIME_ERROR("Direct mapped cache must have at least one line");
        }
        break;

    case CacheKind::TwoWay:
        if (totalLines < 2)
        {
            THROW_RUNTIME_ERROR("2-way cache must have at least 2 lines");
        }
        if (totalLines % 2 != 0)
        {
            THROW_RUNTIME_ERROR("2-way cache must have even number of lines");
        }
        break;

    case CacheKind::FourWay:
        if (totalLines < 4)
        {
            THROW_RUNTIME_ERROR("4-way cache must have at least 4 lines");
        }
        if (totalLines % 4 != 0)
        {
            THROW_RUNTIME_ERROR("4-way cache must have number of lines divisible by 4");
        }
        break;

    case CacheKind::EightWay:
        if (totalLines < 8)
        {
            THROW_RUNTIME_ERROR("8-way cache must have at least 8 lines");
        }
        if (totalLines % 8 != 0)
        {
            THROW_RUNTIME_ERROR("8-way cache must have number of lines divisible by 8");
        }
        break;

    case CacheKind::Full:
        if (totalLines < 1)
        {
            THROW_RUNTIME_ERROR("Fully associative cache must have at least one line");
        }
        break;
    }
}

/**
 * Validates address bit allocations
 * Ensures the sum of tag, index and offset bits equals 64 (for 64-bit addresses)
 */
void Configuration::validateAddressBits() const
{
    if (offsetBits + indexBits + tagBits != 64)
    {
        // std::ostringstream errorMsg
        THROW_RUNTIME_ERROR(
            std::string("Address bits do not sum to 64: ") +
            "offset(" + std::to_string(offsetBits) + ")" +
            "index(" + std::to_string(indexBits) + ")" +
            "tag(" + std::to_string(tagBits) + ")" +
            "= " + std::to_string(offsetBits + indexBits + tagBits)
        );
    }
}