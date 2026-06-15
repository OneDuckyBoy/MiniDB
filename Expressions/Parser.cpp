#include "Parser.h"
#include "BetweenExpr.h"
#include "BinaryOpExpr.h"
#include "ColumnExpr.h"
#include "FunctionExpr.h"
#include "LiteralExpr.h"
#include "Tokenizer.h"
#include "UnaryOpExpr.h"
#include "../Util/StringUtil.h"
using strutil::toUpperCopy;

const Token & Parser::peek() const {
    return tokens[pos];
}

const Token & Parser::advance() {
    return tokens[pos++];
}

bool Parser::check(const TokenType type) const {
    return peek().type == type;
}

bool Parser::checkText(const string& t) const {
    return peek().text == t;
}

bool Parser::match(const string& t){
    if (checkText(t)) {
        advance();
        return true;
    }
    return false;
}

const Token & Parser::expect(TokenType type, const string &msg) {
    if (!check(type)) {
        throw std::runtime_error("Parse error: "+ msg+ "(received '"+peek().text+"')");
    }
    return advance();
}
ExprPtr Parser::parseOr() {
    ExprPtr left = parseAnd();

    while (check(TokenType::IDENT) && toUpperCopy(peek().text) == "OR") {
        advance();                                   // изяж OR
        ExprPtr right = parseAnd();
        left = std::make_unique<BinaryOpExpr>("OR", std::move(left), std::move(right));
    }
    return left;
}



ExprPtr Parser::parseAnd() {
    ExprPtr left = parseNot();
    while (check(TokenType::IDENT) && toUpperCopy(peek().text) == "AND") {
        advance();                                   // изяж AND
        ExprPtr right = parseNot();
        left = std::make_unique<BinaryOpExpr>("AND", std::move(left), std::move(right));
    }
    return left;
}

ExprPtr Parser::parseNot() {
    //NOT x
    if (check(TokenType::IDENT)&&toUpperCopy(peek().text) == "NOT") {
        advance();// изяждане на NOT
        ExprPtr operand = parseNot();  // за да може да се правят забавни работи от типа NOT NOT x
        return std::make_unique<UnaryOpExpr>("NOT", std::move(operand));
    }
    return parseComparison();
}

ExprPtr Parser::parseComparison() {
    ExprPtr left = parseAddSub();

    // обикновено сравнение
    if (check(TokenType::OPERATOR) &&
        (checkText("=") || checkText("!=") ||
         checkText("<") || checkText(">") ||
         checkText("<=") || checkText(">="))) {

        std::string op = advance().text;
        ExprPtr right = parseAddSub();
        return std::make_unique<BinaryOpExpr>(op, std::move(left), std::move(right));
    }


    // BETWEEN low AND high
    if (check(TokenType::IDENT) && toUpperCopy(peek().text) == "BETWEEN") {
        advance();                                   // изяж BETWEEN
        ExprPtr low = parseAddSub();                 // долна граница
        // изискваме AND
        if (!(check(TokenType::IDENT) && toUpperCopy(peek().text) == "AND"))
            throw std::runtime_error("Parse error: expected AND in BETWEEN");
        advance();                                   // изяж AND
        ExprPtr high = parseAddSub();                // горна граница
        return std::make_unique<BetweenExpr>(
            std::move(left), std::move(low), std::move(high));
    }

    return left;
}

ExprPtr Parser::parseAddSub() {
    ExprPtr left = parseMulDiv();

    while (check(TokenType::OPERATOR) &&
           (checkText("+") || checkText("-"))) {
        std::string op = advance().text;        // изяж + или -
        ExprPtr right = parseMulDiv();           // дясната страна от по-горното ниво
        left = std::make_unique<BinaryOpExpr>(op, std::move(left), std::move(right));
           }
    return left;
}

ExprPtr Parser::parseMulDiv() {
    ExprPtr left = parseUnary();
    while (check(TokenType::OPERATOR) &&
          (checkText("*") || checkText("/"))) {
        std::string op = advance().text;        // изяж * или /
        ExprPtr right = parseUnary();          // дясната страна
        left = std::make_unique<BinaryOpExpr>(op, std::move(left), std::move(right));
          }
    return left;
}

ExprPtr Parser::parseUnary() {

    if (check(TokenType::OPERATOR) && checkText("-")) {
        advance();
        ExprPtr operand = parseUnary();
        // -x == 0-x
        ExprPtr zero = std::make_unique<LiteralExpr>(Value(0));

        return std::make_unique<BinaryOpExpr>("-", std::move(zero), std::move(operand));
    }
    // +x == x
    if (check(TokenType::OPERATOR) && checkText("+")) {
        advance(); //nom nom
        return parseUnary();
    }

    // сега да се видят x NOT_NULL, x IS_NOT_NULL
    //вземаме x -a
    ExprPtr expr = parsePrimary();

    if (check(TokenType::IDENT)) {
        std::string up = toUpperCopy(peek().text);
        if (up == "IS_NULL") {
            advance();
            return std::make_unique<UnaryOpExpr>("IS_NULL", std::move(expr));
        }
        if (up == "IS_NOT_NULL") {
            advance();
            return std::make_unique<UnaryOpExpr>("IS_NOT_NULL", std::move(expr));
        }
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    const Token& t = peek();

    if (t.type==TokenType::NUMBER) {
        advance();
        if (t.text.find('.') != std::string::npos) {
            return std::make_unique<LiteralExpr>(Value(std::stod(t.text)));
        } else {
            return std::make_unique<LiteralExpr>(Value(std::stoi(t.text)));
        }
    }

    if (t.type == TokenType::STRING) {
        advance();
        return std::make_unique<LiteralExpr>(Value(t.text));
    }

    if (t.type==TokenType::LPAREN) {
        advance();
        ExprPtr expr = parseOr();
        expect(TokenType::RPAREN, "expected ')'");
        return expr;
    }

    if (t.type == TokenType::IDENT) {
        string upper = toUpperCopy(t.text);

        if (upper =="TRUE" ) {
            advance();
            return std::make_unique<LiteralExpr>(Value(true));
        }else if (upper =="FALSE") {
            advance();
            return std::make_unique<LiteralExpr>(Value(false));
        }else if (upper =="NULL") {
            advance();
            return std::make_unique<LiteralExpr>(Value::makeNull());
        }

        //започваме функциите : )
        if (pos + 1 < tokens.size() && tokens[pos + 1].type == TokenType::LPAREN) {
            string fName = upper;
            advance();//името
            advance();//(

            std::vector<ExprPtr> args;
            if (!check(TokenType::RPAREN)) {

                args.push_back(parseOr());
                while (check(TokenType::COMMA)) {
                    advance();                    // изяж ','
                    args.push_back(parseOr());
                }
            }
            expect(TokenType::RPAREN, "expected ')' after function arguments");
            return std::make_unique<FunctionExpr>(fName,std::move(args));
        }
        advance();
        return std::make_unique<ColumnExpr>(t.text);
    }
    throw std::runtime_error("Parse error: unexpected token '" + t.text + "'");
}



ExprPtr Parser::parse() {
    ExprPtr e = parseOr();
    expect(TokenType::END, "expected end of expression");
    return e;
}
ExprPtr Parser::parsePartial() {
    return parseOr();
}

ExprPtr parseExpression(const std::string &text) {
    Tokenizer tk(text);
    Parser p(tk.tokenize());
    return p.parse();
}






