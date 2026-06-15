#ifndef MINIDB_PARSERBASE_H
#define MINIDB_PARSERBASE_H
#include <string>
#include <vector>
#include "../Value.h"
#include "../Expressions/Parser.h"
#include "../Expressions/Tokenizer.h"

class ParserBase {
    protected:
    Parser parser;

    explicit ParserBase(const std::string& text)
        : parser(Tokenizer(text).tokenize()) {}

    bool isKeyword(const std::string& kw) const;
    bool matchKeyword(const std::string& kw);
    void expectKeyword(const std::string& kw);
    void expectLParen();
    void expectRParen();
    void expectComma();

    std::string expectIdent(const std::string& what);
    Value parseLiteralValue();

    Column parseColumn();
    void   parseType(Column& col);
    void   parseConstraints(Column& col);
};


#endif //MINIDB_PARSERBASE_H