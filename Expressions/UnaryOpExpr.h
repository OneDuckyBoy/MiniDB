#ifndef MINIDB_UNARYOPEXPR_H
#define MINIDB_UNARYOPEXPR_H
#include "Expression.h"


class UnaryOpExpr :public Expression{

private:
    std::string op;
    ExprPtr operand;
public:
    // op: "NOT" или "IS_NULL"
    UnaryOpExpr(std::string op, ExprPtr operand)
            : op(std::move(op)), operand(std::move(operand)) {}

    [[nodiscard]] Value evaluate(const Row &row, const Table &table) const override;

};


#endif //MINIDB_UNARYOPEXPR_H