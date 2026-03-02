/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 25.02.2026
 */

#include <cstdint>
#include <string>
#include <vector>
#include <iostream>

#include "resultPrinter.hpp"

using namespace std;


BlankTile::BlankTile() {
    // 5 x 9
    content = {
        "         ",
        "         ",
        "         ",
        "         ",
        "         "
    };
}

BlankTile::BlankTile(string lastRow) {
    // 5 x 9
    content = {
        "         ",
        "         ",
        "         ",
        "         ",
        lastRow
    };
}

ColumnTile::ColumnTile(uint32_t columntNum) {
    string colNumStr;
    if (columntNum < 10) {
        colNumStr = "|   " + to_string(columntNum) + "    ";
    } else if (columntNum < 100) {
        colNumStr = "|   " + to_string(columntNum) + "   ";
    } else if (columntNum < 1000) {
        colNumStr = "|  " + to_string(columntNum) + "   ";
    } else {
        colNumStr = "|  " + to_string(columntNum) + "  ";
    }
    
    // 5 x 9
    content = {
        "|        ",
        "|        ",
        colNumStr,
        "|        ",
        "|________"
    };
}

RowTile::RowTile(uint32_t rowNum) {
    string rowNumStr;
    if (rowNum < 10) {
        rowNumStr = "    " + to_string(rowNum) + "   |";
    } else if (rowNum < 100) {
        rowNumStr = "   " + to_string(rowNum) + "   |";
    } else if (rowNum < 1000) {
        rowNumStr = "   " + to_string(rowNum) + "  |";
    } else {
        rowNumStr = "  " + to_string(rowNum) + "  |";
    }
    
    // 9 x 5
    content = {
        "        |",
        "        |",
        rowNumStr,
        "        |",
        "________|"
    };
}

NodeTile::NodeTile(uint32_t conn1, uint32_t conn2, string funcName, uint32_t nodeIndex) {
    string nodeIndexStr;
    if (nodeIndex < 10) {
        nodeIndexStr = "   n" + to_string(nodeIndex) + "    ";
    } else if (nodeIndex < 100) {
        nodeIndexStr = "   n" + to_string(nodeIndex) + "   ";
    } else if (nodeIndex < 1000) {
        nodeIndexStr = "  n" + to_string(nodeIndex) + "   ";
    } else if (nodeIndex < 10000) {
        nodeIndexStr = "  n" + to_string(nodeIndex) + "  ";
    } else if (nodeIndex < 100000) {
        nodeIndexStr = " n" + to_string(nodeIndex) + "  ";
    } else {
        nodeIndexStr = " n" + to_string(nodeIndex) + " ";
    }

    string conn1Str;
    if (conn1 < 10) {
        conn1Str = "c1: " + to_string(conn1) + "    ";
    } else if (conn1 < 100) {
        conn1Str = "c1: " + to_string(conn1) + "   ";
    } else if (conn1 < 1000) {
        conn1Str = "c1: " + to_string(conn1) + "  ";
    } else if (conn1 < 10000) {
        conn1Str = "c1: " + to_string(conn1) + " ";
    } else if (conn1 < 100000) {
        conn1Str = "c1: " + to_string(conn1);
    } else {
        conn1Str = "c1:" + to_string(conn1);
    }

    string conn2Str;
    if (conn2 < 10) {
        conn2Str = "c2: " + to_string(conn2) + "    ";
    } else if (conn2 < 100) {
        conn2Str = "c2: " + to_string(conn2) + "   ";
    } else if (conn2 < 1000) {
        conn2Str = "c2: " + to_string(conn2) + "  ";
    } else if (conn2 < 10000) {
        conn2Str = "c2: " + to_string(conn2) + " ";
    } else if (conn2 < 100000) {
        conn2Str = "c2: " + to_string(conn2);
    } else {
        conn2Str = "c2:" + to_string(conn2);
    }

    string funcStr;
    int funcNameLen = funcName.length();
    if (funcNameLen < 2) {
        funcStr = "    " + funcName + "    ";
    } else if (funcNameLen < 3) {
        funcStr = "   " + funcName + "    ";
    } else if (funcNameLen < 4) {
        funcStr = "   " + funcName + "   ";
    } else if (funcNameLen < 5) {
        funcStr = "  " + funcName + "   ";
    } else if (funcNameLen < 6) {
        funcStr = "  " + funcName + "  ";
    } else if (funcNameLen < 7) {
        funcStr = " " + funcName + "  ";
    } else if (funcNameLen < 8) {
        funcStr = " " + funcName + " ";
    } else if (funcNameLen < 9) {
        funcStr = funcName + " ";
    } else {
        funcStr = funcName;
    }

    // 5 x 9
    content = {
        nodeIndexStr,
        conn1Str,
        funcStr,
        conn2Str,
        "         "
    };
}

OutputTile::OutputTile(uint32_t outputNum, uint32_t connection) {
    string outputStr;
    if (outputNum < 10) {
        outputStr = "   o" + to_string(outputNum) + "    ";
    } else if (outputNum < 100) {
        outputStr = "   o" + to_string(outputNum) + "   ";
    } else {
        outputStr = "  o" + to_string(outputNum) + "   ";
    }

    string connStr;
    if (connection < 10) {
        connStr = "c: " + to_string(connection) + "     ";
    } else if (connection < 100) {
        connStr = "c: " + to_string(connection) + "    ";
    } else if (connection < 1000) {
        connStr = "c: " + to_string(connection) + "   ";
    } else if (connection < 10000) {
        connStr = "c: " + to_string(connection) + "  ";
    } else if (connection < 100000) {
        connStr = "c: " + to_string(connection) + " ";
    } else {
        connStr = "c: " + to_string(connection);
    }

    // 5 x 9
    content = {
        "         ",
        outputStr,
        "   OUT   ",
        connStr,
        "         "
    };
}

ResultPrinter::ResultPrinter(uint32_t numRows, uint32_t numCols) : rows(numRows), cols(numCols) {
    grid.resize(rows);
    for (uint32_t i = 0; i < rows; ++i) {
        grid[i].resize(cols);
    }
}

vector<unique_ptr<Tile>>& ResultPrinter::operator[](uint32_t rowIndex) {
    if (rowIndex >= rows) {
        throw out_of_range("RowTile index out of range");
    }
    return grid[rowIndex];
}

void ResultPrinter::print(ostream* outStream) {
    for (uint32_t i = 0; i < rows; i++) {
        for (size_t line = 0; line < TILE_HEIGHT; line++) {
            // Print the corresponding line from each tile in the row
            for (uint32_t j = 0; j < cols; ++j) {
                if (grid[i][j]) {
                    *outStream << grid[i][j]->content[line];
                } else {
                    // Print blank space if a tile is missing
                    *outStream << "         ";
                }
            }
            *outStream << endl;
        }
    }
}