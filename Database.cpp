#include "Database.h"
#include <iostream>
#include <stdexcept>
#include "Expressions/Expression.h"
using std::cout;
int Database::tableIndex(const string &tableName) const {
    for (size_t i = 0; i < tables.size(); ++i) {
        if (tables[i].getName() == tableName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
std::vector<std::string> Database::tableNames() const {
    std::vector<std::string> names;
    names.reserve(tables.size());
    for (const Table& t : tables) {
        names.push_back(t.getName());
    }
    return names;
}

bool Database::hasTable(const string &tableName) const {
    return tableIndex(tableName) != -1;

}

Table & Database::getTable(const string &tableName) {
    int idx = tableIndex(tableName);
    if (idx == -1) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }
    return tables[idx];
}

const Table & Database::getTable(const string &tableName) const {
    int idx = tableIndex(tableName);
    if (idx == -1) {
        throw std::runtime_error("Table '" + tableName + "' does not exist");
    }
    return tables[idx];
}

bool Database::createTable(const Table &t, string &err) {
    if (hasTable(t.getName())) {
        err = "Table '" + t.getName() + "' already exists";
        return false;
    }
    tables.push_back(t);
    return true;
}

bool Database::dropTable(const string &tableName, string &err) {
    int idx = tableIndex(tableName);
    if (idx == -1) {
        err = "Table '" + tableName + "' does not exist";
        return false;
    }
    tables.erase(tables.begin() + idx);
    return true;
}

bool Database::renameTable(const string &oldName, const string &newName, string &err) {
    int idx = tableIndex(oldName);
    if (idx == -1) {
        err = "Table '" + oldName + "' does not exist";
        return false;
    }
    if (hasTable(newName)) {
        err = "Table '" + newName + "' already exists";
        return false;
    }
    tables[idx].setName(newName);
    return true;
}

void Database::showTables() const {
    cout << "Tables in database '" << name << "':\n";
    if (tables.empty()) {
        cout << "  (none)\n";
        return;
    }
    for (const Table& t : tables) {
        cout << "  " << t.getName() << "\n";
    }
}

bool Database::checkForeignKeysForRow(const Table &childTable, const Row &candidate, string &err) const {
    const vector<Column>& childCols = childTable.getColumns();

    for (size_t c = 0; c < childCols.size(); ++c) {
        const Column& col = childCols[c];
        if (!col.foreignKey.has_value()) continue;

        const ForeignKey& fk = col.foreignKey.value();

        const Value& childVal = candidate[c];
        if (childVal.isNull()) continue;

        if (!hasTable(fk.refTable)) {
            err = "FK error: referenced table '" + fk.refTable + "' does not exist";
            return false;
        }
        const Table& parent = getTable(fk.refTable);

        int parentIdx = parent.columnIndex(fk.refColumn);
        if (parentIdx == -1) {
            err = "FK error: referenced column '" + fk.refColumn +
                  "' does not exist in table '" + fk.refTable + "'";
            return false;
        }

        bool found = false;
        for (const Row& prow : parent.getRows()) {
            if (prow[parentIdx].equals(childVal)) {
                found = true;
                break;
            }
        }
        if (!found) {
            err = "FK violation: value '" + childVal.toString() +
                  "' in column '" + col.name +
                  "' not found in " + fk.refTable + "(" + fk.refColumn + ")";
            return false;
        }
    }
    return true;
}

bool Database::isReferencedByOthers(const string &parentTableName, const string &parentColName, const Value &keyValue,
    string &err) const {
    if (keyValue.isNull()) return false;

    for (const Table& t : tables) {
        const vector<Column>& cols = t.getColumns();

        for (size_t c = 0; c < cols.size(); ++c) {
            const Column& col = cols[c];
            if (!col.foreignKey.has_value()) continue;

            const ForeignKey& fk = col.foreignKey.value();
            if (fk.refTable != parentTableName) continue;
            if (fk.refColumn != parentColName) continue;

            for (const Row& row : t.getRows()) {
                if (row[c].equals(keyValue)) {
                    err = "Cannot delete/update: row is referenced by table '" +
                          t.getName() + "' column '" + col.name + "'";
                    return true;
                }
            }
        }
    }

    return false;
}

bool Database::insertRow(const string &tableName, const std::vector<std::string> &colNames, const Row &values,
    string &err) {
    int idx = tableIndex(tableName);
    if (idx == -1) {
        err = "Table '" + tableName + "' does not exist";
        return false;
    }
    Table& table = tables[idx];

    vector<string> cols = colNames;
    if (cols.empty()) {
        for (const Column& c : table.getColumns())
            cols.push_back(c.name);
    }

    Row full;
    long long nextAutoInc;
    if (!table.buildRow(cols, values, full, nextAutoInc, err))
        return false;

    if (!checkForeignKeysForRow(table, full, err))
        return false;

    if (!table.appendValidated(full, nextAutoInc, err))
        return false;

    return true;
}

int Database::updateRows(const std::string& tableName,
                         const std::vector<std::string>& setCols,
                         const std::vector<ExprPtr>& setExprs,
                         const ExprPtr& whereExpr,
                         std::string& err) {
    Table& t = getTable(tableName);

    auto pred = [&](const Row& row) -> bool {
        if (!whereExpr) return true;
        Value cond = whereExpr->evaluate(row, t);
        return cond.getType() == Type::BOOL && cond.asBool();
    };

    auto fkCheck = [&](const Row& candidate, std::string& e) -> bool {
        return checkForeignKeysForRow(t, candidate, e);
    };

    return t.updateRows(setCols, setExprs, pred, fkCheck, err);
}

int Database::deleteRows(const std::string& tableName,
                         const ExprPtr& whereExpr,
                         std::string& err) {
    Table& t = getTable(tableName);
    const std::vector<Column>& cols = t.getColumns();
    const std::vector<Row>& allRows = t.getRows();


    std::vector<bool> remove(allRows.size(), false);

    for (size_t i = 0; i < allRows.size(); ++i) {
        const Row& row = allRows[i];

        bool match = true;
        if (whereExpr) {
            Value cond = whereExpr->evaluate(row, t);
            match = (cond.getType() == Type::BOOL && cond.asBool());
        }
        if (!match) continue;

        for (size_t c = 0; c < cols.size(); ++c) {
            if (isReferencedByOthers(tableName, cols[c].name, row[c], err)) {
                return -1;   // err е сетнат от isReferencedByOthers; нищо не трием
            }
        }

        remove[i] = true;
    }


    size_t idx = 0;
    int n = t.deleteRows([&](const Row&) -> bool {
        return remove[idx++];
    });

    return n;
}

void Database::loadTable(Table t) {
    tables.push_back(std::move(t));
}

