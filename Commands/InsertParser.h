#ifndef MINIDB_INSERTPARSER_H
#define MINIDB_INSERTPARSER_H

#include <string>
#include <vector>

#include "ParserBase.h"
#include "../Value.h"

struct InsertData {
    std::string tableName;
    std::vector<std::string> columns;            // празно = всички
    std::vector<std::vector<Value>> rows;        // 1 или повече реда
};

class InsertParser : public ParserBase {
    std::vector<std::string> parseColumnList();
    std::vector<Value> parseValueRow();

public:
    explicit InsertParser(const std::string& text) : ParserBase(text) {}
    InsertData parse();
};


#endif //MINIDB_INSERTPARSER_H