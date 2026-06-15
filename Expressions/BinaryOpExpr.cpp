#include "BinaryOpExpr.h"

bool BinaryOpExpr::Operator_AND(Value l, Value r, Value &value1) const {
    if (op=="AND") {
        if (!l.isNull() && l.asBool()==false) {
            value1 = Value(false);
            return true;
        }
        if (!r.isNull() && r.asBool()==false) {
            value1 = Value(false);
            return true;
        }
        if (l.isNull() || r.isNull()) {
            value1 = Value::makeNull();
            return true;
        }
        value1 = Value(true);
        return true;
    }
    return false;
}

bool BinaryOpExpr::Operator_OR(Value l, Value r, Value &value1) const {
    if (op == "OR") {
        // TRUE OR нещо = TRUE
        if (!l.isNull() && l.asBool() == true) {
            value1 = Value(true);
            return true;
        }
        if (!r.isNull() && r.asBool() == true) {
            value1 = Value(true);
            return true;
        }
        if (l.isNull() || r.isNull()) {
            value1 = Value::makeNull();
            return true;
        }
        value1 = Value(false);
        return true;
    }
    return false;
}

bool BinaryOpExpr::OperatorComparisonsNum(Value l, Value r, Value &value1) const {
    if (op == "=") {
        value1 = Value(l.compare(r) == 0);
        return true;
    }
    if (op == "!=") {
        value1 = Value(l.compare(r) != 0);
        return true;
    }
    if (op == "<") {
        value1 = Value(l.compare(r) <  0);
        return true;
    }
    if (op == ">") {
        value1 = Value(l.compare(r) >  0);
        return true;
    }
    if (op == "<=") {
        value1 = Value(l.compare(r) <= 0);
        return true;
    }
    if (op == ">=") {
        value1 = Value(l.compare(r) >= 0);
        return true;
    }
    return false;
}

bool BinaryOpExpr::Operator_Math_Op(Value l, Value r, Value &value1) const {
    if (op == "+" || op == "-" || op == "*" || op == "/") {
        if (!l.isNumeric() || !r.isNumeric())
            throw std::runtime_error("Arithmetic on non-numeric value");
        double a = l.numericAsDouble();
        double b = r.numericAsDouble();
        double res = 0;

        if (op == "+") {
            res = a + b;
        }
        else if (op == "-") {
            res = a - b;
        }
        else if (op == "*") {
            res = a * b;
        }
        else if (op == "/") {
            if (b == 0.0) throw std::runtime_error("Division by zero");
            res = a / b;
        }

        if (op != "/" &&
            l.getType() == Type::INT && r.getType() == Type::INT) {
            value1 = Value(static_cast<int>(res));
            return true;
        }
        value1 = Value(res);
        return true;
    }
    return false;
}

Value BinaryOpExpr::evaluate(const Row &row, const Table &table) const {
    Value l = left->evaluate(row, table);
    Value r = right->evaluate(row, table);

    Value value1;
    if (Operator_AND(l, r, value1)) return value1;
    Value value2;
    if (Operator_OR(l, r, value1)) return value1;

    if (l.isNull() || r.isNull()) return Value::makeNull();

    Value value3;
    if (OperatorComparisonsNum(l, r, value1)) return value1;


    Value value4;
    if (Operator_Math_Op(l, r, value1)) return value1;

    throw std::runtime_error("Unsupported binary operation: " + op);
}


