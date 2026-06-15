#ifndef MINIDB_DELETEPARSER_H
#define MINIDB_DELETEPARSER_H


#include <string>
#include "ParserBase.h"
#include "../Expressions/Expression.h"

using std::string;

struct DeleteData {
    string  tableName;
    ExprPtr whereExpr;
};

class DeleteParser : public ParserBase {
public:
    explicit DeleteParser(const string& text) : ParserBase(text) {}
    DeleteData parse();
};

#endif //MINIDB_DELETEPARSER_H