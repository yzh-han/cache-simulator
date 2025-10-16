/**
 * error.hpp
 * 
 * Provides error handling utilities for the simulator.
 * Simplifies throwing exceptions with detailed location information.
 */

#pragma once
#include <string>
#include <sstream>
#include <stdexcept>

/**
 * Throws a runtime error with detailed source location information
 * 
 * @param message Error message
 * @param func Function name from __func__
 * @param file Source file from __FILE__
 * @param line Line number from __LINE__
 */
inline void throwRuntimeError(const std::string & message,
                              const char* func,
                              const char* file,
                              int line) {
   std::ostringstream errorMsg;
   errorMsg << "+++ "
            << file << ":" << line << " in " << func << ":\n"
            << "\t -> " <<message;

   throw std::runtime_error(errorMsg.str());
}


/**
 * Macro to simplify error throwing with automatic location information
 * Usage: THROW_RUNTIME_ERROR("Error message")
 */
#define THROW_RUNTIME_ERROR(msg) \
        throwRuntimeError((msg), __func__, __FILE__, __LINE__)
        