
#include "UnaryOpExpr.h"
#include <stdexcept>
Value UnaryOpExpr::evaluate(const Row &row, const Table &table) const {

    Value v = operand->evaluate(row, table);

    if (op == "IS_NULL") {
        return Value(v.isNull());
    }
    if (op == "IS_NOT_NULL") {
        return Value(!v.isNull());
    }
    else if (op == "NOT") {
        if (v.isNull()) {
            return Value::makeNull();
        }
        return Value(!v.asBool());
    }
    throw std::runtime_error("Unknown unary operator: " + op);
}
