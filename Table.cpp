

#include "Table.h"

#include <iostream>
#include <stdexcept>

#include "Expressions/Expression.h"
#include "Expressions/Parser.h"

int Table::columnIndex(const string &colName) const {
    for (size_t i = 0; i < cols.size(); ++i) {
        if (cols[i].name == colName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

const Column & Table::getColumn(const std::string &colName) const {
    int idx = columnIndex(colName);
    if (idx < 0) {
        throw std::runtime_error("Column '" + colName + "' does not exist");
    }
    return cols[idx];
}

void Table::setName(const string &n) { name = n; }

void Table::addColumnDef(const Column &col) {

    col.validateDefinition();
    if (columnIndex(col.name) != -1) {
        throw std::runtime_error("Column '" + col.name + "' already exists");
    }

    if (col.isPrimaryKey) {
        for (const auto& c: cols) {
            if (c.isPrimaryKey) {
                throw std::runtime_error("There can be only one PRIMARY_KEY (column '"+c.name+"')");
            }
        }
    }
    cols.push_back(col);
}

void Table::addColumn(const Column &col) {

    addColumnDef(col);

    for (Row& row : rows) {
        if (col.defaultValue.has_value()) {
            row.push_back(*col.defaultValue);   // DEFAULT стойност
        } else {
            row.push_back(Value::makeNull());   // иначе NULL
        }
    }

}

void Table::dropColumn(const std::string &colName) {
    int idx = columnIndex(colName);
    if (idx == -1) {
        throw std::runtime_error("Column '" + colName + "' does not exist");
    }

    for (Row& row : rows) {
        row.erase(row.begin() + idx);
    }

    cols.erase(cols.begin() + idx);

}

bool Table::insertRow(const vector<string>& colNames, const Row& values, string& err) {
    Row full;
    long long nextAutoInc;
    if (!buildRow(colNames, values, full, nextAutoInc, err)) return false;
    return appendValidated(full, nextAutoInc, err);
}

bool Table::insertRow(const Row& values, string& err) {
    vector<string> colNames;
    colNames.reserve(cols.size());
    for (const Column& c : cols) colNames.push_back(c.name);
    return insertRow(colNames, values, err);
}
void Table::loadRow(const Row &row) {
    rows.push_back(row);
}

void Table::truncate() {
    rows.clear();
    //по MySQL варианта - да се нулира
    autoIncCounter = 0;
}

bool Table::validateRow(const Row &currentRow,const Row *skipRow,string &err)  const {
    for (int i = 0; i < cols.size(); ++i) {
        const Column& col = cols[i];
        const Value& v = currentRow[i];

        if (col.isPrimaryKey && v.isNull()) {
            err = "PRIMARY_KEY cannot be NULL: column '" + col.name + "'";
            return false;
        }
        if (col.isNotNull && v.isNull()) {
            err = "NOT_NULL constraint failed: column '" + col.name + "'";
            return false;
        }
        if (!v.isNull() && !col.acceptsType(v.getType())) {
            err = "Type mismatch in column '" + col.name + "'";
            return false;
        }

        if (col.checkExpr.has_value()) {
            try {
                ExprPtr tree = parseExpression(col.checkExpr.value());
                Value result = tree->evaluate(currentRow, *this);
                // блокираме само при точно FALSE; NULL и TRUE минават
                if (!result.isNull() && result.asBool() == false) {
                    err = "CHECK constraint failed for column '" + col.name +
                          "': " + col.checkExpr.value();
                    return false;
                }
            } catch (const std::exception& e) {
                err = "Error evaluating CHECK for column '" + col.name +
                      "': " + e.what();
                return false;
            }
        }

        if ((col.isUnique || col.isPrimaryKey)&&!v.isNull()) {
            for (const Row& existing : rows) {
                if (&existing == skipRow) {continue;}
                if (existing[i].equals(v)) {
                    err = "UNIQUE constraint failed: column '" + col.name
                        + "' value '" + v.toString() + "' already exists";
                    return false;
                }
            }
        }
    }
    return true;
}

void Table::describe() const {
    std::cout << "Table: " << name << "\n";
    for (const Column& col : cols) {
        std::cout << "  " << col.name
                  << " | " << col.typeToString()
                  << " | " << col.constraintsToString()
                  << "\n";
    }
}

long long Table::getAutoInc() const {
    return autoIncCounter;
}

void Table::setAutoInc(long long v) {
    autoIncCounter = v;
}

void Table::modifyColumn(const std::string &colName, const Column &newCol) {

    newCol.validateDefinition();

    const int idx = columnIndex(colName);
    if (idx == -1) {
        throw std::runtime_error("Column '" + colName + "' does not exist");
    }

    std::vector<Value> converted;
    converted.reserve(rows.size());
    for (const Row& row : rows) {
        converted.push_back(convertValue(row[idx], newCol.type));
    }

    if (newCol.type == Type::VARCHAR) {
        for (const Value& v : converted) {
            if (!v.isNull() && static_cast<int>(v.asString().size()) > newCol.varcharLength) {
                throw std::runtime_error("Cannot modify column '" + colName
                    + "': existing value too long for VARCHAR("
                    + std::to_string(newCol.varcharLength) + ")");
            }
        }
    }

    if (newCol.isNotNull) {
        for (const Value& v : converted) {
            if (v.isNull()) {
                throw std::runtime_error("Cannot modify column '" + colName
                    + "': NOT_NULL violated by existing NULL value");
            }
        }
    }



    if (newCol.isUnique || newCol.isPrimaryKey) {
        for (size_t a = 0; a < converted.size(); ++a) {
            if (converted[a].isNull()) continue;
            for (size_t b = a + 1; b < converted.size(); ++b) {
                if (converted[a].equals(converted[b])) {
                    throw std::runtime_error("Cannot modify column '" + colName
                        + "': UNIQUE violated by existing duplicate values");
                }
            }
        }
    }



    for (size_t k = 0; k < rows.size(); ++k) {
        rows[k][idx] = converted[k];
    }
    cols[idx] = newCol;

}

Value Table::convertValue(const Value &v, Type targetType) {
    if (v.isNull()) {
        return Value::makeNull();
    }
    const Type fromType = v.getType();
    if (fromType == targetType) {return v;}

    switch (targetType) {
        case Type::DOUBLE:
            if (fromType == Type::INT) {
                return Value(static_cast<double>(v.asInt()));
            }
            if (fromType == Type::BOOL){
                return Value(v.asBool() ? 1.0 : 0.0);
            }
            break;

        case Type::INT:
            if (fromType == Type::DOUBLE) {
                return Value(static_cast<int>(v.asDouble()));
            }
            if (fromType == Type::BOOL) {
                return Value(v.asBool() ? 1 : 0);
            }
            break;

        case Type::BOOL:
            if (fromType == Type::INT){return Value(v.asInt() != 0);}
            if (fromType == Type::DOUBLE) {
                return Value(v.asDouble() != 0.0);
            }
            if (fromType == Type::VARCHAR) {
                return Value(!v.asString().empty());
            }
            break;
        case Type::VARCHAR:

            return Value(v.toString().c_str());
        default:
            break;
    }
    throw std::runtime_error("Cannot convert value '" + v.toString()
        + "' to the target type");

}

bool Table::applySetExprs(Row &candidate, const Row &oldRow, const std::vector<int> &setIdx,
    const std::vector<std::string> &setCols, const std::vector<ExprPtr> &setExprs, std::string &err) const {
    for (size_t k = 0; k < setIdx.size(); ++k) {
        try {
            Value newVal = setExprs[k]->evaluate(oldRow, *this);
            candidate[setIdx[k]] = newVal;
        } catch (const std::exception& e) {
            err = "Error evaluating SET for column '" + setCols[k] +
                  "': " + e.what();
            return false;
        }
    }
    return true;
}

bool Table::buildRow(const vector<string>& colNames, const Row& values,
                     Row& outRow, long long& nextAutoInc, string& err) const {
    if (colNames.size() != values.size()) {
        err = "Column count doesn't match value count";
        return false;
    }

    Row fullRow(cols.size(), Value::makeNull());
    vector<bool> provided(cols.size(), false);

    for (size_t i = 0; i < colNames.size(); ++i) {
        const int idx = columnIndex(colNames[i]);
        if (idx == -1) {
            err = "Unknown column '" + colNames[i] + "'";
            return false;
        }
        fullRow[idx]  = values[i];
        provided[idx] = true;
    }

    nextAutoInc = autoIncCounter;
    for (size_t i = 0; i < cols.size(); ++i) {
        if (provided[i]) continue;
        const Column& col = cols[i];
        if (col.isAutoIncrement) {
            fullRow[i] = Value(static_cast<int>(++nextAutoInc));
        } else if (col.defaultValue.has_value()) {
            fullRow[i] = *col.defaultValue;
        }
    }

    outRow = std::move(fullRow);
    return true;
}

bool Table::appendValidated(const Row& fullRow, long long committedAutoInc, string& err) {
    if (!validateRow(fullRow, nullptr, err))
        return false;
    rows.push_back(fullRow);
    autoIncCounter = committedAutoInc;
    return true;
}

