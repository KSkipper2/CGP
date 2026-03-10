/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#ifndef FILE_HANDLER_HPP
#define FILE_HANDLER_HPP

#include <string>
#include <fstream>

using namespace std;


ifstream openFile(const string& filePath);

void closeFile(ifstream& file);

string getUniqueStr();


#endif // FILE_HANDLER_HPP