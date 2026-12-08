/**
 * VUT FIT
 * Following research after Bachelor's Thesis 
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 03.12.2026
 */

#include <cstdint>
#include <exception>
#include <stdexcept>

#include "metrics.hpp"

using namespace std;

/**
 * INFO
 * 
 * For all following comments the definition of symbols is as follows:
 * C_ij = value of matrix cell at coodinates i, j; i.e. sample count whose true class is i and whose predicted class was j
 * D_k  = diagonal cell C_kk; TP = true positive cnt for class k
 * R_k  = sum over the row k
 * P_k  = sum over the column k
 * N    = sum over the whole matrix; i.e. the total number of samples 
*/


/**
 * @brief Initializes ConfusionMatrix to K x (K + 1) dimensions
 */
ConfusionMatrix::ConfusionMatrix(uint64_t classCnt) : classCnt(classCnt) {
    matrix.resize(classCnt, vector<uint64_t>(classCnt + 1, 0));
}

/**
 * @brief Returns N (sum of all matrix cells)
 */
uint64_t ConfusionMatrix::matrixSum() {
    uint64_t sum = 0;

    for (uint64_t x = 0; x < classCnt; x++) {
        for (uint64_t y = 0; y < classCnt + 1; y++) {
            sum += matrix[x][y];
        }
    }

    return sum;
}

/**
 * @brief Returns sum over given row
 * 
 * Out of bounds access is not checked, because this is a private function - valid row index is expected
 */
uint64_t ConfusionMatrix::rowSum(uint64_t row) {
    uint64_t rowSum = 0;

    for (uint64_t y = 0; y < classCnt + 1; y++) {
        rowSum += matrix[row][y];
    }

    return rowSum;
}

/**
 * @brief Returns sum over given column
 * 
 * Out of bounds access is not checked, again valid row index is expected
 */
uint64_t ConfusionMatrix::columnSum(uint64_t column) {
    uint64_t columnSum = 0;

    for (uint64_t x = 0; x < classCnt; x++) {
        columnSum += matrix[x][column];
    }

    return columnSum;
}

/**
 * @brief Returns overall accuracy
 *
 * Acc = Sum of all D_k / N
 */
double ConfusionMatrix::getAccuracy() {
    uint64_t tpSum = 0;
    
    for (uint64_t i = 0; i < classCnt; i++) {
        tpSum += matrix[i][i];
    }

    uint64_t N = this->matrixSum();

    return static_cast<double>(tpSum) / N;
}

/**
 * @brief Returns precision for given class
 *
 * Pcs_k = D_k / P_k
 */
double ConfusionMatrix::getClassPrecision(uint64_t classIdx) {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t P_k = columnSum(classIdx);
    uint64_t D_k = matrix[classIdx][classIdx];

    return static_cast<double>(D_k) / P_k;
}

/**
 * @brief Returns recall for given class
 *
 * Rec_k = D_k / R_k
 */
double ConfusionMatrix::getClassRecall(uint64_t classIdx) {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t R_k = rowSum(classIdx);
    uint64_t D_k = matrix[classIdx][classIdx];

    return static_cast<double>(D_k) / R_k;
}

/**
 * @brief Returns F1 score for given class
 * 
 * F1_k = 2 * D_k / (R_k + P_k)
 */
double ConfusionMatrix::getClassF1(uint64_t classIdx) {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t D_k = matrix[classIdx][classIdx];
    uint64_t R_k = rowSum(classIdx);
    uint64_t P_k = columnSum(classIdx);

    return (2.0f * D_k) / (R_k + P_k);
}


/**
 * @brief returns macro-F1 score (average between F1 scores for each class)
 * 
 * F1 = Sum of all F1_k / K
 */
// double ConfusionMatrix::getF1() {
//     double F1_sum = 0;
    
//     for (uint64_t i = 0; i < classCnt; i++) {
//         F1_sum += getClassF1(i);
//     }

//     return F1_sum / classCnt;
// }
