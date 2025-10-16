/**
 * line.hpp
 * 
 * Defines the cache line structure used in the simulator.
 * Includes metadata needed for different replacement policies.
 */

#pragma once

#include <chrono>

/**
 * Cache line structure
 * 
 * Contains the core data and metadata for a single cache line:
 * - Valid bit: indicates if the line contains valid data
 * - Tag: identifies the memory block stored in the line
 * - Replacement policy metadata: frequency counter and timestamp
 */
struct Line
{
    bool valid{false};          // Valid bit (false = empty line)
    size_t tag{0};              // Tag bits from memory address
    
    size_t frequency{0};        // Access counter for LFU policy
    std::chrono::steady_clock::time_point lastUsedTime{}; // Timestamp
};
