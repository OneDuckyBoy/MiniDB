#include "ResultSet.h"
#include <iostream>
using std::cout;

void printResultSet(const ResultSet &rs) {
    const size_t numOfCols = rs.headers.size();

    //вземане на ширината
    vector<size_t> width(numOfCols, 0);
    //базова ширина - ширината на името на колоната
    for (size_t c = 0; c < numOfCols; ++c) {
        width[c] = rs.headers[c].size();
    }
    //ако трябва правим колоната по-широка
    for (const vector<Value>& row: rs.rows) {
        for (size_t c = 0; c < numOfCols; ++c) {
            size_t currWidth = row[c].toString().size();
            if (currWidth > width[c]) {width[c] = currWidth;}
        }
    }

    // разделителна линия: +-----+-----+
    auto printSeparator = [&]() {
        cout << "+";
        for (size_t c = 0; c < numOfCols; ++c) {
            cout << string(width[c] + 2, '-') << "+";   // +2 за интервалите
        }
        cout << "\n";
    };

    // един ред: | val | val |
    auto printRow = [&](const vector<string>& cells) {
        cout << "|";
        for (size_t c = 0; c < numOfCols; ++c) {
            const string& cell = cells[c];
            cout << " " << cell << string(width[c] - cell.size(), ' ') << " |";
        }
        cout << "\n";
    };

    printSeparator();
    printRow(rs.headers);
    printSeparator();

    for (const vector<Value>& row: rs.rows) {
        vector<string> cells;
        cells.reserve(numOfCols);
        for (size_t c = 0; c < numOfCols; ++c) {
            cells.push_back(row[c].toString());
        }
        printRow(cells);
    }
    printSeparator();

    size_t n = rs.rows.size();
    if (n == 1) cout << "1 row in set.\n";
    else        cout << n << " rows in set.\n";
}
