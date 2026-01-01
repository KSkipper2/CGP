/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#ifndef DATASET_PARSER_HPP
#define DATASET_PARSER_HPP

using namespace std;


enum ParseState {
    RELATION,
    ATTRIBUTE,
    DATA
};


bool parseDataset(ifstream& file, DatasetCharacteristics& dataset);

#endif // DATASET_PARSER_HPP