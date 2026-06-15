#ifndef MINIDB_FUNCTIONEXPR_H
#define MINIDB_FUNCTIONEXPR_H
#include "Expression.h"


class FunctionExpr: public Expression{
private:
    //UPPER, LOWER, LENGTH, ROUND, IFNULL, SQRT, POWER, ABS
    std::string name;
    std::vector<ExprPtr> args;

public:
    FunctionExpr(std::string name, std::vector<ExprPtr> args)
       : name(std::move(name)), args(std::move(args)) {}

    Value evaluate(const Row& row, const Table& table) const override;
};


#endif //MINIDB_FUNCTIONEXPR_H