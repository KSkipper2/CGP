/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 25.04.2026
 */

#ifndef HELPER_FUNCTIONS_HPP
#define HELPER_FUNCTIONS_HPP

#include <ostream>
#include <string_view>
#include <array>

#include "runSettings.hpp"

using namespace std;


void printFormatedTime(ostream& stream, double seconds);

/**
 * @brief Returns string representation of given threshold mode
 * 
 * String representation is deliberately chosen to be in the same format as in command line arguments,
 * if there is a need to parse such names in future use-cases
 */
constexpr string_view getThresholdModeName(ThresholdMode mode) {
    constexpr array<string_view, 3> thresholdModeName = {"quantization", "quantiles", "kmeans"};
    return thresholdModeName[static_cast<size_t>(mode)];
}

/**
 * @brief Returns string representation of given encoding mode
 * 
 * String representation is deliberately chosen to be in the same format as in command line arguments,
 * if there is a need to parse such names in future use-cases
 */
constexpr string_view getEncodingModeName(EncodingMode mode) {
    constexpr array<string_view, 3> encodingModeName = {"binary", "gray", "onehot"};
    return encodingModeName[static_cast<size_t>(mode)];
}

/**
 * @brief Returns string representation of given mutation strategy
 * 
 * String representation is deliberately chosen to be in the same format as in command line arguments,
 * if there is a need to parse such names in future use-cases
 */
constexpr string_view getMutationStrategyName(MutationStrategy strategy) {
    constexpr array<string_view, 5> mutationStrategyName = {"any", "noduplicate", "untilactive", "activestatic", "activeupdate"};
    return mutationStrategyName[static_cast<size_t>(strategy)];
}

/**
 * @brief Returns string representation of given fitness function
 * 
 * String representation is deliberately chosen to be in the same format as in command line arguments,
 * if there is a need to parse such names in future use-cases
 */
constexpr string_view getFitnessFunctionName(FitnessFunction fitnessFunction) {
    constexpr array<string_view, 3> fitnessFunctionName = {"bits", "vectors", "percentage"};
    return fitnessFunctionName[static_cast<size_t>(fitnessFunction)];
}

#endif // HELPER_FUNCTIONS_HPP