#include "Tokenizer.h"
#include <cctype>
#include <stdexcept>
using std::string;
using std::vector;
char Tokenizer::peek() const {
    if (atEnd()) {
        return '\0';
    }
    return src[pos];
}

char Tokenizer::advance() {
    return src[pos++];
}

bool Tokenizer::atEnd() const {
    return pos>=src.size();
}

void Tokenizer::skipWhitespace() {
    while (!atEnd() && std::isspace(static_cast<unsigned char>(peek())))
        advance();
}

Token Tokenizer::readNumber() {
    string num;
    bool seenDot= false;

    while (!atEnd()) {
        char c = peek();
        if (c-'0' >= 0 && c-'0' <= 9) {
            num += advance();
        }else if (c=='.'&& !seenDot) {
            seenDot = true;
            num += advance();
        }else {
            break;
        }
    }
    return Token(TokenType::NUMBER, std::move(num));
}

Token Tokenizer::readString() {
    advance();// преминаваме през първата кавичка
    string s;
    while (!atEnd()) {
        char c = advance();

        if (c == '\'') {
            if (peek() == '\'') {//при двойна единична кавичка добавяме една(ескейпвам я)
                s += '\'';        // добавяме една '
                advance();
            }else {
                return Token(TokenType::STRING, s);
            }
        }else {
            s += c;
        }
    }
    throw std::runtime_error("Unterminated string literal");
}

Token Tokenizer::readIdent() {

    string ident;
    while (!atEnd()) {
        char c = peek();
        if (isalnum(static_cast<unsigned char>(c))||c=='_'||c=='.') {
            ident+=advance();
        }else {
            break;
        }
    }
    return Token(TokenType::IDENT, ident);
}

Token Tokenizer::readOperator() {
    char c = advance();
    //!=
    if (c == '!' ) {
        if (peek() == '=') { advance(); return Token(TokenType::OPERATOR, "!="); }
        throw std::runtime_error("Unexpected '!' (did you mean '!='?)");
    }
    if (c == '<') {
        //<=
        if (peek() == '=') { advance(); return Token(TokenType::OPERATOR, "<="); }
        return Token(TokenType::OPERATOR, "<");
    }
    if (c == '>') {
        //>=
        if (peek() == '=') { advance(); return Token(TokenType::OPERATOR, ">="); }
        return Token(TokenType::OPERATOR, ">");
    }


    if (c == '=' || c == '+' || c == '-' || c == '*' || c == '/') {
        return Token(TokenType::OPERATOR, std::string(1, c));
    }

    throw std::runtime_error("Unexpected character '" + string(1, c) + "'");

}

std::vector<Token> Tokenizer::tokenize() {
    vector <Token> tokens;
    while (true) {
        skipWhitespace();
        if (atEnd()) {
            break;
        }
        char c = peek();
        if (c==';') {
            advance();
            break;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            tokens.push_back(readNumber());
        }
        else if (c == '\'') {
            tokens.push_back(readString());
        }
        else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            tokens.push_back(readIdent());
        }
        else if (c == '(') {
            advance(); tokens.push_back(Token(TokenType::LPAREN, "("));
        }
        else if (c == ')') {
            advance(); tokens.push_back(Token(TokenType::RPAREN, ")"));
        }
        else if (c == ',') {
            advance(); tokens.push_back(Token(TokenType::COMMA,  ","));
        }
        else {
            // всичко останало би трябвало да е един от вс оператори
            tokens.push_back(readOperator());
        }
    }
    tokens.push_back(Token(TokenType::END, ""));   // слага се END накрая
    return tokens;
}
