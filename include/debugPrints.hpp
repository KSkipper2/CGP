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

#ifdef DEBUG
    #define DEBUG_PRINT(x) std::cerr << "[DEBUG " << __FUNCTION__ << ":" << __LINE__ << "] " << x << std::endl
#else
    #define DEBUG_PRINT(x)
#endif

void hex_dump(std::ostream& os, const void* data, size_t size);

#endif // DEBUG_PRINTS_HPP