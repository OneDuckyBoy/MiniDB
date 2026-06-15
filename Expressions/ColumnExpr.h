#ifndef MINIDB_COLUMNEXPR_H
#define MINIDB_COLUMNEXPR_H
#include "Expression.h"


class ColumnExpr :public Expression{
    string colName;
    public:
    explicit ColumnExpr(string colName):colName(std::move(colName)){}
    Value evaluate(const Row& row, const Table& table) const override;

};


#endif //MINIDB_COLUMNEXPR_H