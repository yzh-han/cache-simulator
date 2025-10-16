/**
 * Cache.cpp
 * 
 * Implementation of the Cache class and its core operations.
 * Handles memory access, line replacement and statistics tracking.
 */

#include "Cache.hpp"
#include <iostream>

// Initialise static counters
size_t Cache::mainMemoryAccessCount = 0;
size_t Cache::totalAccessCount = 0;

/**
 * Initialises cache with specified parameters
 */
Cache::Cache(const std::string &t_name,
             const size_t t_size,
             const size_t t_lineSize,
             const std::string &t_kind,
             const std::string &t_policy
) : m_configuration{
    Configuration(t_name, t_size, t_lineSize, t_kind, t_policy)},
    m_lines(m_configuration.lineNum)
{
    mainMemoryAccessCount = 0;
    totalAccessCount = 0;

    m_lineMask = ~(m_configuration.lineSize - 1);
    m_offsetMask = m_configuration.lineSize - 1;
    m_indexMask = ((static_cast<size_t>(1) << m_configuration.indexBits) - 1)
                  << m_configuration.offsetBits;
    m_indexShift = m_configuration.offsetBits;
    m_tagShift = m_configuration.offsetBits + m_configuration.indexBits;
}


/**
 * Handles memory accesses, including those that span multiple cache lines
 * 
 * @param t_addr Starting memory address to access
 * @param t_size Size of memory access in bytes
 */
void Cache::access(size_t t_addr, size_t t_size)
{
    // Handle zero-size access case
    if (t_size == 0) return;
    
    // Avoid recursion by using a loop - recursion has call overhead
    while (t_size > 0) {
        // Align to cache line boundary
        size_t currentLineAddr = getAddrAccessLineStart(t_addr);
        
        // Access this cache line
        accessLine(currentLineAddr);
        
        // Calculate next line address and remaining bytes
        size_t nextLineAddr = currentLineAddr + m_configuration.lineSize;
        size_t bytesProcessed = std::min(nextLineAddr - t_addr, t_size);
        
        // Update for next iteration
        t_addr = nextLineAddr;
        t_size -= bytesProcessed;
    }
}

/**
 * Processes a single cache line access
 * Core logic for cache hit/miss determination and statistics tracking
 * 
 * @param t_addrAccessLineStart Address aligned to cache line boundary
 * @return Reference to the accessed cache line
 */
const Line& Cache::accessLine(size_t t_addrAccessLineStart) {
    totalAccessCount++;
    
    // Cache calculation results to avoid recomputation
    const size_t tag = getTag(t_addrAccessLineStart);
    const size_t index = getIndex(t_addrAccessLineStart);
    const size_t lineIndexBase = index * m_configuration.setSize;
    

    // Avoid bounds checking with direct array access
    for (size_t i = 0; i < m_configuration.setSize; i++) {
        Line& line = m_lines[lineIndexBase + i];
        
        // Check for hit - combine conditions to reduce branches
        if (line.valid && line.tag == tag) {
            m_hitCount++;
            updateLineHit(line);
            return line;
        }
    }

    // Cache miss handling
    m_missCount++;

    // Select victim line according to policy
    Line& victimLine = getVictimLine(t_addrAccessLineStart);

    // Access next level cache or main memory
    if(m_nextLevelCache) 
    {
        m_nextLevelCache->accessLine(t_addrAccessLineStart);
    }
    // if no next level cache, get data form main memory
    else
    {
        mainMemoryAccessCount++;
    }

    // update victimline
    updateLineMiss(victimLine, tag);
    return victimLine;
}


/**
 * Sets the next level cache in the hierarchy
 */
void Cache::setNextLevelCache(std::unique_ptr<Cache> t_nextLevelCache) {
    m_nextLevelCache = std::move(t_nextLevelCache);
}
