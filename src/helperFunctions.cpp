/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 25.04.2026
 */

#include <ostream>
#include <iomanip>

#include "helperFunctions.hpp"

using namespace std;


/**
 * @brief Prints given time into output stream in format HH:MM:SS
 * 
 * @param stream Output stream to print into
 * @param seconds Time in seconds
 */
void printFormatedTime(ostream& stream, double seconds) {
    long long totalSeconds = static_cast<long long>(seconds);
    long long hours = totalSeconds / 3600;
    long long minutes = (totalSeconds % 3600) / 60;
    long long secs = totalSeconds % 60;

    stream << setfill('0') << setw(2) << hours << ":"
           << setfill('0') << setw(2) << minutes << ":"
           << setfill('0') << setw(2) << secs;
}