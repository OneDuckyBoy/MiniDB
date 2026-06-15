#include "Column.h"

#include <stdexcept>

string Column::typeToString() const {
    switch (type) {
        case Type::INT:
            return "INT";
        case Type::DOUBLE:
            return "DOUBLE";
        case Type::BOOL:
            return "BOOL";
        case Type::VARCHAR:
            return "VARCHAR(" + std::to_string(varcharLength) + ")";
        default:
            return "UNKNOWN";
    }
}

string Column::constraintsToString() const {
    string result;

    auto add = [&](const string& part) {
        if (!result.empty()) result += " ";   // интервал между частите
        result += part;
    };

    if (isPrimaryKey)    add("PRIMARY_KEY");
    if (isAutoIncrement) add("AUTO_INCREMENT");
    if (isNotNull)       add("NOT_NULL");
    if (isUnique)        add("UNIQUE");

    if (defaultValue)    add("DEFAULT " + defaultValue->toString());
    if (checkExpr)       add("CHECK(" + *checkExpr + ")");
    if (foreignKey)      add("FOREIGN_KEY " + foreignKey->refTable
                                            + "(" + foreignKey->refColumn + ")");

    return result;
}

bool Column::acceptsType(Type t) const {
    if (t == Type::NULL_T) return true;
    if (type == Type::DOUBLE && t == Type::INT) return true;
    return t == type;
}

void Column::validateDefinition() const {
    if (type == Type::VARCHAR && varcharLength <= 0) {
        throw std::runtime_error("VARCHAR length must be positive (got "
            + std::to_string(varcharLength) + ")");
    }
}
