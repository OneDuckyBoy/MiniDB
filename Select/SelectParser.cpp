#include "SelectParser.h"
#include "../Util/StringUtil.h"
using strutil::toUpperCopy;


string SelectParser::tokensToText(size_t from, size_t to) const {
    string result;
    for (size_t i = from; i < to; ++i) {
        const Token& t = parser.tokenAt(i);

        bool needSpace = !result.empty();
        if (t.type == TokenType::COMMA || t.type == TokenType::RPAREN)
            needSpace = false;
        if (!result.empty() && result.back() == '(')
            needSpace = false;

        if (needSpace) result += ' ';

        if (t.type == TokenType::STRING)
            result += "'" + t.text + "'";
        else
            result += t.text;
    }
    return result;
}

void SelectParser::expectLParen(const string &msg){
    if (!parser.checkType(TokenType::LPAREN)) {
        throw std::runtime_error("SELECT parse error: " + msg +
                                 " (received '" + parser.peek().text + "')");
    }
    parser.advance();
}

bool SelectParser::isKeyword(const string &kw) const {
    return parser.checkType(TokenType::IDENT) &&
           toUpperCopy(parser.peek().text) == kw;
}

bool SelectParser::matchKeyword(const string& kw) {
    if (isKeyword(kw)) {
        parser.advance();
        return true;
    }
    return false;
}


void SelectParser::expectKeyword(const string& kw, const string& msg) {
    if (!matchKeyword(kw)) {
        throw std::runtime_error("SELECT parse error: " + msg +
                                 " (received '" + parser.peek().text + "')");
    }
}

void SelectParser::parseSelectClause(SelectQuery &q) {

    if (parser.checkType(TokenType::OPERATOR) && parser.peek().text == "*") {
        parser.advance();
        q.selectAll = true;
        return;
    }
    while (true) {
        SelectItem item;


        string up = parser.checkType(TokenType::IDENT)?
        toUpperCopy(parser.peek().text) :"";
        bool isAgg = (up == "COUNT" || up == "SUM" || up == "AVG" || up == "MIN" || up == "MAX");

        if (isAgg) {
            size_t aggStart = parser.position();
            AggKind kind = AggKind::NONE;
            if (up == "COUNT") kind = AggKind::COUNT;
            else if (up == "SUM") kind = AggKind::SUM;
            else if (up == "AVG") kind = AggKind::AVG;
            else if (up == "MIN") kind = AggKind::MIN;
            else if (up == "MAX") kind = AggKind::MAX;

            parser.advance();
            expectLParen("expected '(' after aggregate");

            item.agg = kind;

            if (kind == AggKind::COUNT &&
    parser.checkType(TokenType::OPERATOR) && parser.peek().text == "*") {
                parser.advance();
                item.countStar = true;
    }
            else {
                item.expr = parser.parsePartial();
            }
            if (!(parser.checkType(TokenType::RPAREN))) {
                throw std::runtime_error("SELECT parse error: expected ')' after aggregate argument");
            }
            parser.advance();
            size_t aggEnd = parser.position();
            item.originalText = tokensToText(aggStart, aggEnd);
        }else {
            size_t startTok = parser.position();
            item.expr = parser.parsePartial();
            size_t endTok = parser.position();
            item.originalText = tokensToText(startTok, endTok);

        }

        if (matchKeyword("AS")) {
            if (parser.checkType(TokenType::IDENT) ||parser.checkType(TokenType::STRING)) {
                item.alias = parser.advance().text;
            }else {
                throw std::runtime_error("SELECT parse error: expected alias after AS");
            }
        }

        q.items.push_back(std::move(item));

        if (parser.checkType(TokenType::COMMA)) {
            parser.advance();
            continue;
        }
        break;
    }
}


void SelectParser::parseFromClause(SelectQuery& q) {
    if (!parser.checkType(TokenType::IDENT)) {
        throw std::runtime_error("SELECT parse error: expected table name after FROM");
    }
    q.fromTable = parser.advance().text;


    if (matchKeyword("AS")) {
        if (!parser.checkType(TokenType::IDENT)) {
            throw std::runtime_error("SELECT parse error: expected alias after AS");
        }
        q.fromAlias = parser.advance().text;
    }
}

void SelectParser::parseJoinClause(SelectQuery &q) {
    expectKeyword("JOIN", "expected JOIN");

    if (!parser.checkType(TokenType::IDENT))
        throw std::runtime_error("SELECT parse error: expected table name after JOIN");
    q.joinTable = parser.advance().text;

    if (matchKeyword("AS")) {
        if (!parser.checkType(TokenType::IDENT))
            throw std::runtime_error("SELECT parse error: expected alias after AS");
        q.joinAlias = parser.advance().text;
    }

    expectKeyword("ON", "expected ON after JOIN table");
    q.joinCondition = parser.parsePartial();
    q.hasJoin = true;
}

void SelectParser::parseWhereClause(SelectQuery &q) {
    expectKeyword("WHERE","expected WHERE");
    q.whereExpr = parser.parsePartial();
}

void SelectParser::parseGroupByClause(SelectQuery &q) {

    expectKeyword("GROUP_BY", "expected GROUP_BY");
    while (true) {
        q.groupBy.push_back(parser.parsePartial());
        if (parser.checkType(TokenType::COMMA)) {
            parser.advance();
            continue;
        }
        break;
    }

}

void SelectParser::parseHavingClause(SelectQuery &q) {
    expectKeyword("HAVING", "expected HAVING");

    size_t startTok = parser.position();
    parser.parsePartial();
    size_t endTok = parser.position();

    q.hasHaving = true;
    q.havingText = tokensToText(startTok, endTok);
}

void SelectParser::parseOrderByClause(SelectQuery &q) {
    expectKeyword("ORDER_BY", "expected ORDER_BY");
    while (true) {
        OrderItem oi;
        oi.expr = parser.parsePartial();

        if (matchKeyword("ASC")) {
            oi.descending = false;
        } else if (matchKeyword("DESC")) {
            oi.descending = true;
        }

        q.orderBy.push_back(std::move(oi));

        if (parser.checkType(TokenType::COMMA)) {
            parser.advance();
            continue;
        }
        break;
    }
}

void SelectParser::parseLimitClause(SelectQuery &q) {
    expectKeyword("LIMIT", "expected LIMIT");
    if (!parser.checkType(TokenType::NUMBER))
        throw std::runtime_error("SELECT parse error: expected number after LIMIT");
    string num = parser.advance().text;
    q.hasLimit = true;
    q.limit = std::stoll(num);
}

void SelectParser::parseOffsetClause(SelectQuery &q) {
    expectKeyword("OFFSET", "expected OFFSET");
    if (!parser.checkType(TokenType::NUMBER))
        throw std::runtime_error("SELECT parse error: expected number after OFFSET");
    string num = parser.advance().text;
    q.hasOffset = true;
    q.offset = std::stoll(num);
}

SelectQuery SelectParser::parse() {
    SelectQuery q;

    expectKeyword("SELECT", "expected SELECT");
    parseSelectClause(q);

    expectKeyword("FROM", "expected FROM");
    parseFromClause(q);

    if (isKeyword("JOIN")) parseJoinClause(q);

    if (isKeyword("WHERE"))    parseWhereClause(q);
    if (isKeyword("GROUP_BY")) parseGroupByClause(q);
    if (isKeyword("HAVING"))   parseHavingClause(q);
    if (isKeyword("ORDER_BY")) parseOrderByClause(q);
    if (isKeyword("LIMIT"))    parseLimitClause(q);
    if (isKeyword("OFFSET"))   parseOffsetClause(q);


    if (!parser.atEnd()) {
        throw std::runtime_error("SELECT parse error: unexpected token '" +
                                 parser.peek().text + "'");
    }
    return q;
}
