#include "InsertParser.h"
#include <stdexcept>

std::vector<std::string> InsertParser::parseColumnList() {
    std::vector<std::string> cols;
    expectLParen();
    while (true) {
        cols.push_back(expectIdent("column name"));
        if (parser.checkType(TokenType::COMMA)) { parser.advance(); continue; }
        break;
    }
    expectRParen();
    return cols;
}

std::vector<Value> InsertParser::parseValueRow() {
    std::vector<Value> vals;
    expectLParen();
    while (true) {
        vals.push_back(parseLiteralValue());
        if (parser.checkType(TokenType::COMMA)) { parser.advance(); continue; }
        break;
    }
    expectRParen();
    return vals;
}

InsertData InsertParser::parse() {
    InsertData data;
    expectKeyword("INSERT_INTO");
    data.tableName = expectIdent("table name");

    if (parser.checkType(TokenType::LPAREN))
        data.columns = parseColumnList();

    expectKeyword("VALUES");

    while (true) {
        data.rows.push_back(parseValueRow());
        if (parser.checkType(TokenType::COMMA)) { parser.advance(); continue; }
        break;
    }

    if (!parser.atEnd())
        throw std::runtime_error("Unexpected token after INSERT: '" + parser.peek().text + "'");

    return data;
}
