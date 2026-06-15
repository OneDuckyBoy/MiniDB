#ifndef MINIDB_BETWEENEXPR_H
#define MINIDB_BETWEENEXPR_H
#include "Expression.h"


class BetweenExpr : public Expression{
private:
    ExprPtr value;
    ExprPtr low;
    ExprPtr high;
public:
    BetweenExpr(ExprPtr value, ExprPtr low, ExprPtr high)
        : value(std::move(value)), low(std::move(low)), high(std::move(high)) {}

    Value evaluate(const Row& row, const Table& table) const override;
};


#endif //MINIDB_BETWEENEXPR_H