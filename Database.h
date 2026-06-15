#ifndef MINIDB_DATABASE_H
#define MINIDB_DATABASE_H

#include "Table.h"
#include <vector>
#include <string>

class Database {

private:
    string name;
    vector<Table> tables;
    [[nodiscard]] int tableIndex(const string& tableName) const;

public:
    [[nodiscard]] std::vector<std::string> tableNames() const;
    Database() = default;

    explicit Database(string n) : name(std::move(n)){}
    [[nodiscard]] const string& getName() const { return name; }
    [[nodiscard]] const vector<Table>& getTables() const { return tables; }
    [[nodiscard]] size_t tableCount() const { return tables.size(); }

    [[nodiscard]] bool hasTable(const string& tableName) const;
    [[nodiscard]] Table& getTable(const string& tableName);
    [[nodiscard]] const Table& getTable(const string& tableName) const;


    bool createTable(const Table& t, string& err);
    bool dropTable(const string& tableName, string& err);
    bool renameTable(const string& oldName, const string& newName, string& err);

    void showTables() const;

    bool checkForeignKeysForRow(const Table& childTable,
                                const Row& candidate,
                                string& err) const;

    bool isReferencedByOthers(const string& parentTableName,
                              const string& parentColName,
                              const Value& keyValue,
                              string& err) const;
    bool insertRow(const string& tableName,
                   const std::vector<std::string>& colNames,  // празно = всички
                   const Row& values,
                   string& err);
    int updateRows(const std::string& tableName,
                       const std::vector<std::string>& setCols,
                       const std::vector<ExprPtr>& setExprs,
                       const ExprPtr& whereExpr,
                       std::string& err);

    int deleteRows(const std::string& tableName,
                   const ExprPtr& whereExpr,
                   std::string& err);


    //за зареждане от файл
    void loadTable(Table t);
};


#endif //MINIDB_DATABASE_H