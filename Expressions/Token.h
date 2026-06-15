#ifndef MINIDB_TOKEN_H
#define MINIDB_TOKEN_H

#pragma once
#include <string>

enum class TokenType {
    NUMBER, STRING, IDENT, OPERATOR,
    LPAREN, RPAREN, COMMA, END
};

struct Token {
    TokenType type;
    std::string text;
    Token(TokenType t, std::string s) : type(t), text(std::move(s)) {}
};


#endif //MINIDB_TOKEN_H