
#include "LiteralExpr.h"

Value LiteralExpr::evaluate(const Row &row, const Table &table) const {
    return val;
}
