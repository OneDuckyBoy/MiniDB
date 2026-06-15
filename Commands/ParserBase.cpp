#include "ParserBase.h"
#include "../Util/StringUtil.h"
#include <stdexcept>

using strutil::toUpperCopy;


bool ParserBase::isKeyword(const std::string& kw) const {
    const Token& t = parser.peek();
    return t.type == TokenType::IDENT && toUpperCopy(t.text) == kw;
}

bool ParserBase::matchKeyword(const std::string& kw) {
    if (isKeyword(kw)) { parser.advance(); return true; }
    return false;
}

void ParserBase::expectKeyword(const std::string& kw) {
    if (!matchKeyword(kw))
        throw std::runtime_error("Expected '" + kw + "' but got '" + parser.peek().text + "'");
}

void ParserBase::expectLParen() {
    if (!parser.checkType(TokenType::LPAREN))
        throw std::runtime_error("Expected '(' but got '" + parser.peek().text + "'");
    parser.advance();
}

void ParserBase::expectRParen() {
    if (!parser.checkType(TokenType::RPAREN))
        throw std::runtime_error("Expected ')' but got '" + parser.peek().text + "'");
    parser.advance();
}

void ParserBase::expectComma() {
    if (!parser.checkType(TokenType::COMMA))
        throw std::runtime_error("Expected ',' but got '" + parser.peek().text + "'");
    parser.advance();
}

std::string ParserBase::expectIdent(const std::string& what) {
    if (!parser.checkType(TokenType::IDENT))
        throw std::runtime_error("Expected " + what + " but got '" + parser.peek().text + "'");
    std::string s = parser.peek().text;
    parser.advance();
    return s;
}

Value ParserBase::parseLiteralValue() {
    const Token& t = parser.peek();

    // отрицателно число
    if (t.type == TokenType::OPERATOR && t.text == "-") {
        parser.advance();
        const Token& n = parser.peek();
        if (n.type != TokenType::NUMBER)
            throw std::runtime_error("Expected number after '-' but got '" + n.text + "'");
        std::string num = "-" + n.text;
        parser.advance();
        if (num.find('.') != std::string::npos) return Value(std::stod(num));
        return Value(std::stoi(num));
    }
    if (t.type == TokenType::NUMBER) {
        std::string num = t.text;
        parser.advance();
        if (num.find('.') != std::string::npos) return Value(std::stod(num));
        return Value(std::stoi(num));
    }
    if (t.type == TokenType::STRING) {
        std::string s = t.text;
        parser.advance();
        return Value(s);
    }
    if (t.type == TokenType::IDENT) {
        std::string kw = toUpperCopy(t.text);
        if (kw == "TRUE")  { parser.advance(); return Value(true); }
        if (kw == "FALSE") { parser.advance(); return Value(false); }
        if (kw == "NULL")  { parser.advance(); return Value::makeNull(); }
    }

    throw std::runtime_error("Expected literal value but got '" + t.text + "'");
}

Column ParserBase::parseColumn() {
    if (!parser.checkType(TokenType::IDENT))
        throw std::runtime_error("Expected column name but got '" + parser.peek().text + "'");
    std::string colName = parser.peek().text;
    parser.advance();

    Column col;
    col.name = colName;

    parseType(col);
    parseConstraints(col);

    return col;
}

void ParserBase::parseType(Column& col) {
    if (!parser.checkType(TokenType::IDENT))
        throw std::runtime_error("Expected type but got '" + parser.peek().text + "'");

    std::string typeName = strutil::toUpperCopy(parser.peek().text);
    parser.advance();

    if (typeName == "INT") {
        col.type = Type::INT;
    } else if (typeName == "DOUBLE") {
        col.type = Type::DOUBLE;
    } else if (typeName == "BOOL") {
        col.type = Type::BOOL;
    } else if (typeName == "VARCHAR") {
        col.type = Type::VARCHAR;
        // VARCHAR ( число )
        expectLParen();
        if (!parser.checkType(TokenType::NUMBER))
            throw std::runtime_error("Expected VARCHAR length but got '" + parser.peek().text + "'");
        col.varcharLength = std::stoi(parser.peek().text);
        parser.advance();
        expectRParen();
    } else {
        throw std::runtime_error("Unknown type '" + typeName + "'");
    }
}

void ParserBase::parseConstraints(Column &col) {
     while (true) {
        // край на колоната?
        if (parser.checkType(TokenType::COMMA) ||
            parser.checkType(TokenType::RPAREN) ||
            parser.atEnd()) {
            break;
        }

        if (matchKeyword("PRIMARY_KEY")) {
            col.isPrimaryKey = true;
        }
        else if (matchKeyword("AUTO_INCREMENT")) {
            col.isAutoIncrement = true;
        }
        else if (matchKeyword("NOT_NULL")) {
            col.isNotNull = true;
        }
        else if (matchKeyword("UNIQUE")) {
            col.isUnique = true;
        }
        else if (matchKeyword("DEFAULT")) {
            col.defaultValue = parseLiteralValue();
        }
        else if (matchKeyword("CHECK")) {
            expectLParen();
            std::string exprText;
            int depth = 1;
            while (depth > 0) {
                if (parser.atEnd())
                    throw std::runtime_error("Unterminated CHECK( ... )");

                const Token& t = parser.peek();
                if (t.type == TokenType::LPAREN) depth++;
                else if (t.type == TokenType::RPAREN) {
                    depth--;
                    if (depth == 0) { parser.advance(); break; }
                }

                if (!exprText.empty()) exprText += " ";
                if (t.type == TokenType::STRING)
                    exprText += "'" + t.text + "'";
                else
                    exprText += t.text;

                parser.advance();
            }
            col.checkExpr = exprText;
        }
        else if (matchKeyword("FOREIGN_KEY")) {
            // FOREIGN_KEY refTable ( refColumn )
            if (!parser.checkType(TokenType::IDENT))
                throw std::runtime_error("Expected referenced table after FOREIGN_KEY");
            ForeignKey fk;
            fk.refTable = parser.peek().text;
            parser.advance();

            expectLParen();
            if (!parser.checkType(TokenType::IDENT))
                throw std::runtime_error("Expected referenced column in FOREIGN_KEY");
            fk.refColumn = parser.peek().text;
            parser.advance();
            expectRParen();

            col.foreignKey = fk;
        }
        else {
            throw std::runtime_error("Unknown constraint '" + parser.peek().text + "'");
        }
    }
}
