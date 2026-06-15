

#include "Value.h"

#include <format>

Value Value::makeNull() {
    return {};
    // Value() === {} в този контекст по някаква причина neat
}

bool Value::isNull() const {
    return data.index() == 0;
}

Type Value::getType() const {
    switch (data.index()) {
        case 1:
            return Type::INT; break;
        case 2:
            return Type::DOUBLE; break;
        case 3:
            return Type::BOOL; break;
        case 4:
            return Type::VARCHAR; break;
        default:
            return Type::NULL_T; break;
    }
}

int Value::asInt() const{ return std::get<int>(data); }
double Value::asDouble() const { return std::get<double>(data); }
bool Value::asBool() const { return std::get<bool>(data); }
const string & Value::asString() const { return std::get<string>(data); }

bool Value::isNumeric() const
    {
        return getType() == Type::INT || getType() == Type::DOUBLE;
    }


double Value::numericAsDouble() const {
    if (getType() == Type::INT)    return (double)asInt();
    if (getType() == Type::DOUBLE) return asDouble();
    throw std::runtime_error("Value is not numeric");
}

string Value::toString() const {

    switch (getType()) {
        case Type::NULL_T:
            return "NULL"; break;
        case Type::INT:
            return std::to_string(asInt()); break;
        case Type::BOOL:
            return asBool() ? "TRUE" : "FALSE"; break;
        case Type::VARCHAR:
            return asString(); break;
        case Type::DOUBLE:
           return std::format("{:.2f}", asDouble()); break;
            //форматиране до втория елемент след запетаята, защото така мисля, че е правилно
    }
    return "NULL";
}

int Value::compare(const Value &other) const {
    // INT и DOUBLE се сравняват заедно като числа
    if (isNumeric() && other.isNumeric()) {
        double a = numericAsDouble(), b = other.numericAsDouble();
        return (a < b) ? -1 : (a > b ? 1 : 0);
    }
    if (getType() != other.getType())
        throw std::runtime_error("Cannot compare different types");

    switch (getType()) {
        case Type::BOOL: {
            bool a = asBool(), b = other.asBool();
            return (a == b) ? 0 : (a ? 1 : -1);
        }
        case Type::VARCHAR: {
            const string& a = asString(); const string& b = other.asString();
            return (a < b) ? -1 : (a > b ? 1 : 0);
        }
        default: throw std::runtime_error("Cannot compare these values");
    }
}

bool Value::equals(const Value &other) const {
    if (isNull() || other.isNull()) return false;
    return compare(other) == 0;
}




