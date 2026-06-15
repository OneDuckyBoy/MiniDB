#ifndef MINIDB_TOKENIZER_H
#define MINIDB_TOKENIZER_H

#include "Token.h"
#include <string>
#include <vector>
class Tokenizer {

private:
    std::string src;
    size_t pos = 0;

    char peek() const;          //сегашен символ или '\0' ако сме на края
    char advance();
    bool atEnd() const;
    void skipWhitespace();

    Token readNumber();         // чете 5 / 5.0
    Token readString();         // чете 'Ivan'
    Token readIdent();          // чете gpa / AND / IS_NULL
    Token readOperator();       // чете = != < > <= >= + - * /

    public:
    explicit Tokenizer(std::string input) : src(std::move(input)) {}

    std::vector<Token> tokenize();
};


#endif //MINIDB_TOKENIZER_H