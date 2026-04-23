/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 03.03.2026
 */

// File with default values for various parameters and settings used in the application
// Values moved here to avoid messy includes, duplicite declarations and circular dependencies

#ifndef CONSTANTS_HPP
#define CONSTANTS_HPP

//DEFAULT VALUES
#define DEFAULT_THREAD_CNT 1
#define DEFAULT_EXPERIMENT_RESULTS_FILE_NAME "cgp_experiment_results"

// Data Converter
#define DEFAULT_CGP_BITWIDTH          1
#define DEFAULT_TRAINING_DATA_RATIO   80
#define DEFAULT_MAX_BITS_PER_INPUT    4
#define DEFAULT_MAX_BITS_PER_OUTPUT   8
#define DEFAULT_INPUT_ENCODING_MODE   BINARY
#define DEFAULT_INPUT_THRESHOLD_MODE  QUANTIZATION
#define DEFAULT_OUTPUT_ENCODING_MODE  ONE_HOT
#define DEFAULT_OUTPUT_THRESHOLD_MODE QUANTIZATION 

// CGP
// NOTE: if default mutation strategy is changed, default mutation rate must be changed accordingly (see MutationStrategy declaration for details)
#define DEFAULT_POPULATION_CNT             4
#define DEFAULT_GENERATION_CNT             10000
#define DEFAULT_MUTATION_RATE              0.03
#define DEFAULT_MUTATION_STRATEGY          UNTIL_ACTIVE_CHANGED
#define DEFAULT_MUTATION_STRATEGY_CALLBACK &CGP::mutateUntilActiveChanged
#define DEFAULT_FITNESS_FUNCTION           WRONG_VECTORS
#define DEFAULT_FITNESS_FUNCTION_CALLBACK  &CGP::fitnessWrongVectors


// LIMITS
#define MAX_THREAD_CNT          64
#define MAX_CGP_BITWIDTH        64 // computational maximum is 64 (by using uint64_t), but BITWIDTH should not be higher than BITS_PER_INPUT/OUTPUT, due to the rest of the bits being irrelevant and thus slowing computation
#define MAX_MAX_BITS_PER_INPUT  8  // TODO change horrible name
#define MAX_MAX_BITS_PER_OUTPUT 16 // TODO same

#endif // CONSTANTS_HPP