#include "BetweenExpr.h"

Value BetweenExpr::evaluate(const Row &row, const Table &table) const {
    const Value v  = value->evaluate(row, table);
    const Value lo = low->evaluate(row, table);
    const Value hi = high->evaluate(row, table);

    if (v.isNull() || lo.isNull() || hi.isNull())
        return Value::makeNull();

    // v >= lo  И  v <= hi
    const bool inRange = (v.compare(lo) >= 0) && (v.compare(hi) <= 0);
    return Value(inRange);
}
