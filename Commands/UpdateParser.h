#ifndef MINIDB_UPDATEPARSER_H
#define MINIDB_UPDATEPARSER_H

#include <string>
#include <vector>
#include "ParserBase.h"
#include "../Expressions/Expression.h"   // за ExprPtr

using std::string;
using std::vector;

struct UpdateData {
    string tableName;
    vector<string>  setCols;
    vector<ExprPtr> setExprs;
    ExprPtr whereExpr;        // nullptr ако няма WHERE
};

class UpdateParser : public ParserBase {
public:
    explicit UpdateParser(const string& text) : ParserBase(text) {}

    UpdateData parse();

private:
    void parseSetClause(UpdateData& data);

};


#endif //MINIDB_UPDATEPARSER_H