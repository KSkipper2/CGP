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
#include <algorithm>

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
uint64_t ConfusionMatrix::matrixSum() const {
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
uint64_t ConfusionMatrix::rowSum(uint64_t row) const {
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
uint64_t ConfusionMatrix::columnSum(uint64_t column) const {
    uint64_t columnSum = 0;

    for (uint64_t x = 0; x < classCnt; x++) {
        columnSum += matrix[x][column];
    }

    return columnSum;
}

/**
 * @brief Adds two confusion matrices of the same dimensions together
 * 
 * Operation works exactly as matrix addition. IMPORTANT: the operation is valid only if:
 *  - matrices have the same dimensions
 *  - matrices use the same class ordering
 *  - both matrices contain evaluations of the SAME trained model on two DISJOINT set of samples
 */
ConfusionMatrix& ConfusionMatrix::operator+=(const ConfusionMatrix& other) {
    if (classCnt != other.classCnt) {
        throw std::invalid_argument("Confusion matrices have different dimensions");
    }

    for (uint64_t row = 0; row < classCnt; row++) {
        for (uint64_t col = 0; col < classCnt + 1; col++) {
            matrix[row][col] += other.matrix[row][col];
        }
    }

    return *this;
}

/**
 * @brief Adds two confusion matrices of the same dimensions together
 * 
 * More detailed info in operator += overload, same conditions apply here
*/
ConfusionMatrix ConfusionMatrix::operator+(const ConfusionMatrix& other) const {
    ConfusionMatrix result = *this;
    result += other;
    return result;
}

/**
 * @brief Sets all matrix cells to 0
 */
void ConfusionMatrix::clear() {
    for (auto& row : matrix) {
        std::fill(row.begin(), row.end(), 0);
    }
}

/**
 * @brief Returns overall accuracy
 *
 * Acc = Sum of all D_k / N
 *
 * @return Accuracy, if the matrix is empty (N = 0), returns 0
 */
double ConfusionMatrix::getAccuracy() const {
    uint64_t tpSum = 0;
    
    for (uint64_t i = 0; i < classCnt; i++) {
        tpSum += matrix[i][i];
    }

    uint64_t N = this->matrixSum();

    return N == 0 ? 0.0 : static_cast<double>(tpSum) / N;
}

/**
 * @brief Returns precision for given class
 *
 * Pcs_k = D_k / P_k
 * 
 * @return Precision for given class, if given class was never predicted (i.e. P_k = 0), returns 0
 */
double ConfusionMatrix::getClassPrecision(uint64_t classIdx) const {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t P_k = columnSum(classIdx);
    uint64_t D_k = matrix[classIdx][classIdx];

    return P_k == 0 ? 0.0 : static_cast<double>(D_k) / P_k;
}

/**
 * @brief Returns recall for given class
 *
 * Rec_k = D_k / R_k
 * 
 * @return Recall for given class, if given class has no samples (i.e. R_k = 0), returns 0
 */
double ConfusionMatrix::getClassRecall(uint64_t classIdx) const {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t R_k = rowSum(classIdx);
    uint64_t D_k = matrix[classIdx][classIdx];

    return R_k == 0 ? 0.0 : static_cast<double>(D_k) / R_k;
}

/**
 * @brief Returns F1 score for given class
 * 
 * F1_k = 2 * D_k / (R_k + P_k)
 * 
 * @return F1 score for given class, if given class has no samples and is never predicted (i.e. (R_k + P_k) = 0), returns 0
 */
double ConfusionMatrix::getClassF1(uint64_t classIdx) const {
    if (classIdx >= classCnt) {
        throw out_of_range("Index " + to_string(classIdx) + " is out of bounds");
    }

    uint64_t D_k = matrix[classIdx][classIdx];
    uint64_t R_k = rowSum(classIdx);
    uint64_t P_k = columnSum(classIdx);

    return (R_k + P_k) == 0 ? 0.0 : (2.0 * D_k) / (R_k + P_k);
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
