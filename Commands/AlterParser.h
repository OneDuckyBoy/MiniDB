#ifndef MINIDB_ALTERPARSER_H
#define MINIDB_ALTERPARSER_H

#include <string>

#include "ParserBase.h"
#include "../Column.h"

using std::string;

enum class AlterKind { ADD_COLUMN, DROP_COLUMN, MODIFY_COLUMN };

struct AlterData {
    string     tableName;
    AlterKind  kind;
    Column     column;       // за ADD / MODIFY (пълна дефиниция: тип + ограничения)
    string     columnName;   // за DROP (само име); за MODIFY — коя колона
};

class AlterParser : public ParserBase {
public:
    explicit AlterParser(const string& text) : ParserBase(text) {}
    AlterData parse();
};



#endif //MINIDB_ALTERPARSER_H
