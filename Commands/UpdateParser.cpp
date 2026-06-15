#include "UpdateParser.h"

UpdateData UpdateParser::parse() {
    UpdateData data;

    expectKeyword("UPDATE");
    data.tableName = expectIdent("table name");
    expectKeyword("SET");
    parseSetClause(data);

    if (isKeyword("WHERE")) {
        parser.advance();                       // махаме WHERE
        data.whereExpr = parser.parsePartial(); // целият останал израз
    }

    if (!parser.atEnd()) {
        throw std::runtime_error("Unexpected tokens after UPDATE statement");
    }

    return data;
}
void UpdateParser::parseSetClause(UpdateData& data)  {
    // col = expr [, col = expr]...
    while (true) {
        string col = expectIdent("column name in SET");

        if (parser.peek().type != TokenType::OPERATOR || parser.peek().text != "=") {
            throw std::runtime_error("Expected '=' in SET clause");
        }
        parser.advance();

        // изразът за стойността — parsePartial спира на COMMA или WHERE
        ExprPtr expr = parser.parsePartial();

        data.setCols.push_back(col);
        data.setExprs.push_back(std::move(expr));

        if (parser.peek().type == TokenType::COMMA) {
            parser.advance();
            continue;
        }
        break;
    }
}