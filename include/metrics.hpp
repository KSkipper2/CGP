/**
 * VUT FIT
 * Following research after Bachelor's Thesis 
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 03.12.2026
 */

#ifndef METRICS_HPP
#define METRICS_HPP

#include <vector>
#include <cstdint>

using namespace std;

/**
 * @brief class for encapsulating model metrics
 *
 * Due to the model representation and the model being able to predict invalid class (e.g. the classCnt not being powers of 2
 * or the output encoding being one-hot), the confusin matrix has K x (K + 1) dimensions with the semantic structure being as follows:
 * 
 *              | predicted class 1 | predicted class 2 | predicted class 3 | ... | invalid prediction
 * true class 1 |
 * true class 2 |
 * true class 3 |
 * ...
 * 
 */
class ConfusionMatrix {
    private:
        uint64_t classCnt;
        vector<vector<uint64_t>> matrix;

        uint64_t matrixSum() const;
        uint64_t rowSum(uint64_t row) const;
        uint64_t columnSum(uint64_t column) const;
    public:
        ConfusionMatrix(uint64_t classCnt);
        ~ConfusionMatrix() = default;

        class ConfusionMatrixRow {
                vector<uint64_t>& row;
            public:
                ConfusionMatrixRow(vector<uint64_t>& r) : row(r) {}
                uint64_t& operator[](uint64_t y) { return row.at(y); }
        };

        ConfusionMatrixRow operator[](uint64_t x) { return ConfusionMatrixRow(matrix.at(x)); }
        ConfusionMatrix& operator+=(const ConfusionMatrix& other);
        ConfusionMatrix operator+(const ConfusionMatrix& other) const;

        void clear();

        double getAccuracy() const;
        double getClassPrecision(uint64_t classIdx) const;
        double getClassRecall(uint64_t classIdx) const;
        double getClassF1(uint64_t classIdx) const;
        // double getF1();
};



#endif