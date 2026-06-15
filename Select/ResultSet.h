#ifndef MINIDB_RESULTSET_H
#define MINIDB_RESULTSET_H

#include "../Value.h"
#include <string>
#include <vector>

using std::string;
using std::vector;
struct ResultSet {
    vector<string> headers;     //заглавия на колони
    vector<vector<Value>> rows; //редове
};
//принтира резултата от query-то
void printResultSet(const ResultSet& rs);

#endif //MINIDB_RESULTSET_H