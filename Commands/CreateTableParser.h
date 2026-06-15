#ifndef MINIDB_CREATETABLEPARSER_H
#define MINIDB_CREATETABLEPARSER_H
#include <string>

#include "ParserBase.h"
#include "../Table.h"


using std::string;

class CreateTableParser : public ParserBase{
    string parseTableName();

public:
    explicit CreateTableParser(const string& text) : ParserBase(text) {}
    Table parse();
};

#endif //MINIDB_CREATETABLEPARSER_H