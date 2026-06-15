
#ifndef MINIDB_BINARYOPEXPR_H
#define MINIDB_BINARYOPEXPR_H
#include "Expression.h"


class BinaryOpExpr :public Expression{
private:
    std::string op;
    ExprPtr left;
    ExprPtr right;
public:

    // оператори: "+", "-", "*", "/",
    // "=", "!=", "<", ">", "<=", ">=", "AND", "OR"
    BinaryOpExpr(string op, ExprPtr left, ExprPtr right):
    op(std::move(op)),left(std::move(left)),right(std::move(right)){}

    bool Operator_AND(Value l, Value r, Value &value1) const;

    bool Operator_OR(Value l, Value r, Value &value1) const;

    bool OperatorComparisonsNum(Value l, Value r, Value &value1) const;

    bool Operator_Math_Op(Value l, Value r, Value &value1) const;

    Value evaluate(const Row &row, const Table &table) const override;
};




#endif //MINIDB_BINARYOPEXPR_H
