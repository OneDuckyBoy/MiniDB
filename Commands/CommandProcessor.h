#ifndef MINIDB_COMMANDPROCESSOR_H
#define MINIDB_COMMANDPROCESSOR_H

#include "../DatabaseManager.h"
#include <string>
#include <vector>


using std::string;
using std::vector;



class CommandProcessor {
private:
    DatabaseManager databaseManager;
    bool running = true;

    vector<string> extractStatements(string& buffer);
    string stripComment(const string& line);

    void executeStatement(const string& stmt);


    void handleCreateDatabase(const string& stmt);
    void handleDropDatabase(const string& stmt);
    void handleUse(const string& stmt);
    void handleShowDatabases(const string& stmt);
    void handleShowTables(const string& stmt);
    void handleDropTable(const string& stmt);
    void handleRenameTable(const string& stmt);
    void handleTruncateTable(const string& stmt);
    void handleDescribe(const string& stmt);
    void handleSelect(const string& stmt);
    void handleCreateTable(const string& stmt);
    void handleInsert(const string& stmt);
    void handleUpdate(const string& stmt);
    void handleDelete(const string& stmt);
    void handleAlterTable(const string& stmt);

    void saveToDisk();
    void loadFromDisk();
public:
    CommandProcessor() = default;
    void run();

};
#endif //MINIDB_COMMANDPROCESSOR_H
