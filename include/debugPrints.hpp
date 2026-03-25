/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#ifndef DEBUG_PRINTS_HPP
#define DEBUG_PRINTS_HPP

#include <iostream>
#include <chrono>

#ifdef DEBUG
    #define DEBUG_PRINT(x) std::cerr << "[DEBUG " << __FUNCTION__ << ":" << __LINE__ << "] " << x << std::endl
#else
    #define DEBUG_PRINT(x)
#endif

// NOTE: bool variable 'disableOutput' must be defined in used scope
#define LOG(msg) do { if (!disableOutput) std::cout << msg << std::endl; } while(0)

inline double TIME_ELAPSED(chrono::steady_clock::time_point startTime) {
    std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - startTime;
    return elapsed.count();
}

#endif // DEBUG_PRINTS_HPP