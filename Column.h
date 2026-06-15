#ifndef MINIDB_COLUMN_H
#define MINIDB_COLUMN_H

#include "Value.h"
#include <string>
#include <optional>
#include <utility>

struct ForeignKey {
    string refTable;
    string refColumn;
};


class Column {

public:
    string name;
    Type type;
    int varcharLength = 0;

    bool isPrimaryKey    = false;
    bool isAutoIncrement = false;
    bool isNotNull       = false;
    bool isUnique        = false;

    std::optional<Value> defaultValue;
    std::optional<string> checkExpr; //Check текста
    std::optional<ForeignKey>  foreignKey;
    Column() : type(Type::NULL_T) {}
    Column(string  n, const Type t) : name(std::move(n)), type(t) {}
    [[nodiscard]] string typeToString() const;

    [[nodiscard]] string constraintsToString() const;

    [[nodiscard]] bool acceptsType(Type t) const;

    void validateDefinition() const ;


};


#endif //MINIDB_COLUMN_H