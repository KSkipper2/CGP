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
#include <time.h>

#ifdef DEBUG
    #define DEBUG_PRINT(x) std::cerr << "[DEBUG " << __FUNCTION__ << ":" << __LINE__ << "] " << x << std::endl
#else
    #define DEBUG_PRINT(x)
#endif

#define TIME_ELAPSED(start) (double)(clock()-start)/CLOCKS_PER_SEC

#endif // DEBUG_PRINTS_HPP