/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.02.2026
 */

// File with default values for various parameters and settings used in the application
// Values moved here to avoid messy includes, duplicite declarations and circular dependencies

#ifndef DEFAULTS_HPP
#define DEFAULTS_HPP


// Data Converter
#define DEFAULT_CGP_BITWIDTH        1
#define DEFAULT_TRAINING_DATA_RATIO 80
#define DEFAULT_MAX_BITS_PER_INPUT  4
#define MAX_BITS_PER_OUTPUT         8

// CGP
#define DEFAULT_POPULATION_CNT 4        // LAMBDA
#define DEFAULT_GENERATION_CNT 10000
#define DEFAULT_MUTATION_RATE  0.03      // μ_r

#endif // DEFAULTS_HPP