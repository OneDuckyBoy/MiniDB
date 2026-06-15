#ifndef MINIDB_DATABASEMANAGER_H
#define MINIDB_DATABASEMANAGER_H
#include "Database.h"
#include <vector>
#include <string>

class DatabaseManager {
private:
    vector<Database> databases;
    int currentIdx = -1;

    [[nodiscard]] int databaseIndex(const string& dbName) const;
public:

    DatabaseManager() = default;

    [[nodiscard]] const vector<Database>& getDatabases() const { return databases; }
    [[nodiscard]] size_t databaseCount() const { return databases.size(); }
    [[nodiscard]] bool hasDatabase(const string& dbName)const;

    bool createDatabase(const string& dbName, string& err);
    bool dropDatabase(const string& dbName, string& err);
    bool useDatabase(const string& dbName, string& err);

    void showDatabases() const;



    [[nodiscard]] bool hasCurrent() const { return currentIdx != -1; }
    [[nodiscard]] Database& getCurrent();
    [[nodiscard]] const Database& getCurrent() const;
    [[nodiscard]] const string& getCurrentName() const;

    //за зареждане от файл
    void addLoadedDatabase(Database db);
};


#endif //MINIDB_DATABASEMANAGER_H