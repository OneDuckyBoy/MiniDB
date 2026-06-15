#include "AlterParser.h"
#include <stdexcept>

// ALTER_TABLE <table> ADD_COLUMN <col def>
// ALTER_TABLE <table> DROP_COLUMN <name>
// ALTER_TABLE <table> MODIFY_COLUMN <col def>
AlterData AlterParser::parse() {
    AlterData data;

    expectKeyword("ALTER_TABLE");
    data.tableName = expectIdent("table name");

    if (isKeyword("ADD_COLUMN")) {
        parser.advance();
        data.kind       = AlterKind::ADD_COLUMN;
        data.column     = parseColumn();
        data.columnName = data.column.name;
    }
    else if (isKeyword("DROP_COLUMN")) {
        parser.advance();
        data.kind       = AlterKind::DROP_COLUMN;
        data.columnName = expectIdent("column name");
    }
    else if (isKeyword("MODIFY_COLUMN")) {
        parser.advance();
        data.kind       = AlterKind::MODIFY_COLUMN;
        data.column     = parseColumn();
        data.columnName = data.column.name;
    }
    else {
        throw std::runtime_error(
            "Expected ADD_COLUMN, DROP_COLUMN or MODIFY_COLUMN but got '"
            + parser.peek().text + "'");
    }

    if (!parser.atEnd()) {
        throw std::runtime_error(
            "Unexpected token after ALTER_TABLE statement: '"
            + parser.peek().text + "'");
    }

    return data;
}
