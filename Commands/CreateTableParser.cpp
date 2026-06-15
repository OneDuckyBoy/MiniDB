#include "CreateTableParser.h"
#include "../Util/StringUtil.h"
#include <stdexcept>



std::string CreateTableParser::parseTableName() {
    if (!parser.checkType(TokenType::IDENT))
        throw std::runtime_error("Expected table name but got '" + parser.peek().text + "'");
    std::string name = parser.peek().text;
    parser.advance();
    return name;
}

// CREATE_TABLE name ( col, col, ... )
Table CreateTableParser::parse() {
    expectKeyword("CREATE_TABLE");

    std::string tableName = parseTableName();
    Table table(tableName);

    expectLParen();

    while (true) {
        Column col = parseColumn();
        table.addColumnDef(col);

        if (parser.checkType(TokenType::COMMA)) {
            parser.advance();
            continue;
        }
        break;
    }

    expectRParen();

    if (!parser.atEnd())
        throw std::runtime_error("Unexpected token after table definition: '" + parser.peek().text + "'");

    return table;
}

