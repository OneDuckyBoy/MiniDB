#include "DeleteParser.h"
#include <stdexcept>

DeleteData DeleteParser::parse() {
    DeleteData data;

    expectKeyword("DELETE_FROM");
    data.tableName = expectIdent("table name");

    if (isKeyword("WHERE")) {
        parser.advance();                       // махам WHERE
        data.whereExpr = parser.parsePartial(); // целият останал израз
    }

    if (!parser.atEnd()) {
        throw std::runtime_error("Unexpected tokens after DELETE statement");
    }

    return data;
}
