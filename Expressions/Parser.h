//
// Created by Steli on 2.6.2026 г.
//

#ifndef MINIDB_PARSER_H
#define MINIDB_PARSER_H
#include <vector>
#include "Expression.h"
using std::vector;

#include "Token.h"

class Parser {
private:
    std::vector<Token> tokens;
    size_t pos = 0;

    public:// ще ми трябват в selectParser-a
    [[nodiscard]] const Token& peek() const;
    const Token& advance();
private:
    [[nodiscard]] bool check(TokenType type) const;
    [[nodiscard]] bool checkText(const string& t) const;
    bool match(const string& t);
    const Token& expect(TokenType type,const string& msg);//при грешка

    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseNot();
    ExprPtr parseComparison();
    ExprPtr parseAddSub();
    ExprPtr parseMulDiv();
    ExprPtr parseUnary(); //NOT, IS_NULL, IS_NOT_NULL, -n,+n, NOT
    ExprPtr parsePrimary();//стойности, скоби и финкции

public:
    explicit Parser(vector<Token> _tokens):tokens(std::move(_tokens)) {}
    ExprPtr parse();

    //добавям го за да си спестя мъки с selectParser-a
    ExprPtr parsePartial();//не изисква END и не яде посл ключова дума
    [[nodiscard]] bool checkType(TokenType type) const { return peek().type == type; }
    [[nodiscard]] size_t position() const { return pos; }

    [[nodiscard]] bool atEnd() const { return peek().type == TokenType::END; }
    // за оригиналното име на колона/таблица ми трябва
    [[nodiscard]] const Token& tokenAt(size_t i) const { return tokens[i];}

};
    ExprPtr parseExpression(const std::string& text);


#endif //MINIDB_PARSER_H