#ifndef MINIDB_SELECTQUERY_H
#define MINIDB_SELECTQUERY_H

#include "../Expressions/Expression.h"
#include <string>
#include <vector>

using std::string;
using std::vector;

// агрегати
enum class AggKind {
    NONE,    // обикновен израз (не е агрегат)
    COUNT,
    SUM,
    AVG,
    MIN,
    MAX
};

struct SelectItem {
    AggKind agg = AggKind::NONE;
    bool countStar = false; // true само за COUNT(*)
    ExprPtr expr;
    string alias; // за AS - example: select concat(firstName,' ',lastName) AS 'full name' from people;
    string originalText; // ако няма alias : )
};
struct OrderItem {
    ExprPtr expr;
    bool descending = false;
};
struct SelectQuery {
    bool selectAll = false;

    vector<SelectItem> items;

    string fromTable;

    ExprPtr whereExpr;

    vector<OrderItem> orderBy; // ORDER BY; празно ако няма

    bool   hasLimit  = false;
    long long limit  = 0;
    bool   hasOffset = false;
    long long offset = 0;

    //Join stuff
    bool hasJoin = false;
    string fromAlias; // people as p
    string joinTable; // втората таблица (jobs)
    string joinAlias; // as j
    ExprPtr joinCondition; // ON <условие за join>

    // group by
    vector<ExprPtr> groupBy; // GROUP BY <колони>; празно ако няма

    //having
    bool hasHaving = false;
    string havingText;
};

#endif //MINIDB_SELECTQUERY_H