#ifndef MINIDB_SELECTPARSER_H
#define MINIDB_SELECTPARSER_H

#include "SelectQuery.h"
#include "../Expressions/Parser.h"
#include "../Expressions/Tokenizer.h"
#include <string>
using std::string;
class SelectParser {
private:
    Parser parser;

    [[nodiscard]] string tokensToText(size_t from, size_t to) const;
    void expectLParen(const string& msg) ;
    [[nodiscard]] bool isKeyword(const string& kw) const;
    bool matchKeyword(const string& kw);
    void expectKeyword(const string& kw, const string& msg);


    void parseSelectClause(SelectQuery& q);
    void parseFromClause(SelectQuery& q);
    void parseJoinClause(SelectQuery& q);
    void parseWhereClause(SelectQuery& q);
    void parseGroupByClause(SelectQuery& q);
    void parseHavingClause(SelectQuery& q);
    void parseOrderByClause(SelectQuery& q);
    void parseLimitClause(SelectQuery& q);
    void parseOffsetClause(SelectQuery& q);

public:
    explicit SelectParser(const string& text):parser(Tokenizer(text).tokenize()){}
    SelectQuery parse();
};


#endif //MINIDB_SELECTPARSER_H