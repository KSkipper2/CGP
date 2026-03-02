/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 25.02.2026
 */

#ifndef RESULT_PRINTER_HPP
#define RESULT_PRINTER_HPP

#include <cstdint>
#include <vector>
#include <string>
#include <memory>

#include "dataConverter.hpp"
#include "cgp.hpp"

using namespace std;


#define TILE_WIDTH 9
#define TILE_HEIGHT 5

enum TileType {
    BLANK,
    COLUMN,
    ROW,
    NODE
};

class Tile {
    public:
        vector<string> content;
};

class BlankTile : public Tile {
    public:
        BlankTile();
        BlankTile(string lastRow);
};

class ColumnTile : public Tile {
    public:
        ColumnTile(uint32_t columntNum);
};

class RowTile : public Tile {
    public:
        RowTile(uint32_t rowNum);
};

class NodeTile : public Tile {
    public:
        NodeTile(uint32_t conn1, uint32_t conn2, string funcName, uint32_t nodeIndex);
};

class OutputTile : public Tile {
    public:
        OutputTile(uint32_t outputNum, uint32_t connection);
};


class ResultPrinter {
    private:
        vector<vector<unique_ptr<Tile>>> grid;
        uint32_t rows;
        uint32_t cols;

    public:
        ResultPrinter(uint32_t numRows, uint32_t numCols);

        vector<unique_ptr<Tile>>& operator[](uint32_t rowIndex);

        void print(ostream* outStream);
};

#endif // RESULT_PRINTER_HPP