#include "DatabaseManager.h"
#include <iostream>
using std::cout;

int DatabaseManager::databaseIndex(const string& dbName) const {
    for (size_t i = 0; i < databases.size(); ++i) {
        if (databases[i].getName() == dbName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool DatabaseManager::hasDatabase(const string& dbName) const {
    return databaseIndex(dbName) != -1;
}


bool DatabaseManager::createDatabase(const string &dbName, string &err) {

    if (hasDatabase(dbName)) {
        err = "Database '" + dbName + "' already exists";
        return false;
    }
    databases.push_back(Database(dbName));
    return true;

}

bool DatabaseManager::dropDatabase(const string &dbName, string &err) {
    int idx = databaseIndex(dbName);
    if (idx == -1) {
        err = "Database '" + dbName + "' does not exists and can't be removed";
        return false;
    }
    databases.erase(databases.begin() + idx);

    if (currentIdx ==idx) {
        currentIdx = -1;
    }else if (currentIdx >idx) {
        --currentIdx;
    }

    return true;
}

bool DatabaseManager::useDatabase(const string &dbName, string &err) {
    int idx = databaseIndex(dbName);
    if (idx == -1) {
        err = "Database '" + dbName + "' does not exists";
        return false;
    }
    currentIdx = idx;
    return true;
}

void DatabaseManager::showDatabases() const {
    cout << "Databases:\n";
    if (databases.empty()) {
        cout << "  (none)\n";
        return;
    }
    for (size_t i = 0; i < databases.size(); ++i) {
        cout << "  " << databases[i].getName();
        if (static_cast<int>(i) == currentIdx) {
            cout << "  (current)";
        }
        cout << "\n";
    }
}

Database & DatabaseManager::getCurrent() {
    if (currentIdx == -1) {
        throw std::runtime_error("No database selected (use USE DATABASE first)");
    }
    return databases[currentIdx];
}

const Database & DatabaseManager::getCurrent() const {
    if (currentIdx == -1) {
        throw std::runtime_error("No database selected (use USE DATABASE first)");
    }
    return databases[currentIdx];
}

const string & DatabaseManager::getCurrentName() const {
    return getCurrent().getName();
}

void DatabaseManager::addLoadedDatabase(Database db) {
    databases.push_back(db);
}


