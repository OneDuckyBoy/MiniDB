#ifndef MINIDB_LITERALEXPR_H
#define MINIDB_LITERALEXPR_H
#include "Expression.h"


class LiteralExpr : public Expression{
    Value val;
    public:
    explicit LiteralExpr(Value v):val(std::move(v)){}
    Value evaluate(const Row &row, const Table &table) const override;
};


#endif //MINIDB_LITERALEXPR_H