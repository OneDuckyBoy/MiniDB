#include "CommandProcessor.h"

#include <format>

#include "../Util/StringUtil.h"
#include "../Select/ResultSet.h"
#include "../Select/SelectParser.h"
#include "../Select/SelectEngine.h"
#include "../Table.h"
#include <iostream>
#include "../Util/Persistence.h"
#include "AlterParser.h"
#include "CreateTableParser.h"
#include "DeleteParser.h"
#include "InsertParser.h"
#include "UpdateParser.h"

using strutil::trim;
using strutil::firstWord;

vector<string> CommandProcessor::extractStatements(string &buffer) {
    vector<string> out;
    bool inString = false;
    size_t start = 0;
    for (size_t i = 0; i < buffer.size(); i++) {
        char c = buffer[i];

        if (c == '\'') {
            if (inString && i + 1 < buffer.size() && buffer[i + 1] == '\'') {
                ++i;            // '' escape — прескачаме втората кавичка
                continue;
            }
            inString = !inString;
        } else if (c == ';' && !inString) {
            string stmt = trim(buffer.substr(start, i - start));
            if (!stmt.empty()) out.push_back(stmt);
            start = i + 1;      // следващата команда започва след ';'
        }
    }
    buffer = buffer.substr(start);
    return out;
}

string CommandProcessor::stripComment(const string &line) {
    bool inString  = false;
    for (int i = 0; i < line.length(); i++) {
        char ch = line[i];
        if (ch == '\'') {
            if (inString && i + 1 < line.size() && line[i + 1] == '\'') {
                ++i;
                continue;
            }
            inString = !inString;
        }else if (!inString && ch == '-' && i + 1 < line.size() && line[i + 1] == '-') {
            return line.substr(0, i);
        }
    }
    return line;
}

void CommandProcessor::executeStatement(const string &stmt) {
    string cmd = firstWord(stmt);
    try {
        if (cmd == "EXIT") {
            saveToDisk();
            running =false;
            std::cout << "Goodbye." << '\n';
        }else if (cmd == "CREATE_DATABASE")  handleCreateDatabase(stmt);
        else if (cmd == "DROP_DATABASE")    handleDropDatabase(stmt);
        else if (cmd == "USE")              handleUse(stmt);
        else if (cmd == "SHOW_DATABASES")   handleShowDatabases(stmt);
        else if (cmd == "SHOW_TABLES")      handleShowTables(stmt);
        else if (cmd == "DROP_TABLE")       handleDropTable(stmt);
        else if (cmd == "RENAME_TABLE")     handleRenameTable(stmt);
        else if (cmd == "TRUNCATE_TABLE")   handleTruncateTable(stmt);
        else if (cmd == "DESCRIBE")         handleDescribe(stmt);
        else if (cmd == "SELECT")           handleSelect(stmt);
        else if (cmd == "CREATE_TABLE")     handleCreateTable(stmt);
        else if (cmd == "INSERT_INTO")      handleInsert(stmt);
        else if (cmd == "UPDATE")           handleUpdate(stmt);
        else if (cmd == "DELETE_FROM")      handleDelete(stmt);
        else if (cmd == "ALTER_TABLE")      handleAlterTable(stmt);
        else {
            std::cout << "Error: Unknown command '" << cmd << "'." << '\n';
        }
    } catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << '\n';
    }
}

void CommandProcessor::handleCreateDatabase(const string &stmt) {
    string name = strutil::afterFirstWord(stmt);
    if (name.empty())
        throw std::runtime_error("CREATE_DATABASE requires a database name");

    string err;
    if (!databaseManager.createDatabase(name, err))
        throw std::runtime_error(err);

    std::cout << "Database '" << name << "' created.\n";
}

void CommandProcessor::handleDropDatabase(const string &stmt) {
    string name = strutil::afterFirstWord(stmt);
    if (name.empty())
        throw std::runtime_error("DROP_DATABASE requires a database name");

    string err;
    if (!databaseManager.dropDatabase(name, err))
        throw std::runtime_error(err);

    std::cout << "Database '" << name << "' dropped.\n";
}

void CommandProcessor::handleUse(const string &stmt) {
    string name = strutil::afterFirstWord(stmt);
    if (name.empty())
        throw std::runtime_error("USE requires a database name");

    string err;
    if (!databaseManager.useDatabase(name, err))
        throw std::runtime_error(err);

    std::cout << "Using database '" << name << "'.\n";
}

void CommandProcessor::handleShowDatabases(const string &stmt) {
    ResultSet rs;
    rs.headers.push_back("Database");
    for (const Database& db : databaseManager.getDatabases()) {
        rs.rows.push_back({ Value(db.getName()) });
    }
    printResultSet(rs);
}

void CommandProcessor::handleShowTables(const string &stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    const Database& db = databaseManager.getCurrent();

    ResultSet rs;
    rs.headers.push_back("Table");
    for (const string& tableName : db.tableNames()) {
        rs.rows.push_back({ Value(tableName) });
    }
    printResultSet(rs);
}

void CommandProcessor::handleDropTable(const std::string& stmt) {
    if (!databaseManager.hasCurrent()) {
        std::cout << "Error: No database selected\n";
        return;
    }

    // stmt: "DROP_TABLE <name>" — една ключова дума, после името
    std::string name = strutil::afterFirstWord(stmt);   // "<name>"

    if (name.empty()) {
        std::cout << "Error: Expected table name\n";
        return;
    }

    Database& db = databaseManager.getCurrent();
    std::string err;
    if (db.dropTable(name, err)) {
        std::cout << "Table '" << name << "' dropped.\n";
    } else {
        std::cout << "Error: " << err << "\n";
    }
}

void CommandProcessor::handleRenameTable(const string &stmt) {
    if (!databaseManager.hasCurrent()) {
        std::cout << "Error: No database selected\n";
        return;
    }

    Parser parser(Tokenizer(stmt).tokenize());

    // RENAME_TABLE
    if (parser.peek().type != TokenType::IDENT ||
        strutil::toUpperCopy(parser.peek().text) != "RENAME_TABLE") {
        std::cout << "Error: Expected RENAME_TABLE\n"; return;
        }
    parser.advance();

    // <old>
    if (parser.peek().type != TokenType::IDENT) {
        std::cout << "Error: Expected table name\n"; return;
    }
    std::string oldName = parser.peek().text;   // case-sensitive
    parser.advance();

    // TO
    if (parser.peek().type != TokenType::IDENT ||
        strutil::toUpperCopy(parser.peek().text) != "TO") {
        std::cout << "Error: Expected TO\n"; return;
        }
    parser.advance();

    // <new>
    if (parser.peek().type != TokenType::IDENT) {
        std::cout << "Error: Expected new table name\n"; return;
    }
    std::string newName = parser.peek().text;
    parser.advance();

    Database& db = databaseManager.getCurrent();
    std::string err;
    if (db.renameTable(oldName, newName, err)) {
        std::cout << "Table '" << oldName << "' renamed to '" << newName << "'.\n";
    } else {
        std::cout << "Error: " << err << "\n";
    }
}

void CommandProcessor::handleTruncateTable(const std::string& stmt) {
    if (!databaseManager.hasCurrent()) {
        std::cout << "Error: No database selected\n";
        return;
    }

    std::string name = strutil::afterFirstWord(stmt);   // "<name>"

    if (name.empty()) {
        std::cout << "Error: Expected table name\n";
        return;
    }

    Database& db = databaseManager.getCurrent();
    if (!db.hasTable(name)) {
        std::cout << "Error: Table '" << name << "' does not exist\n";
        return;
    }

    db.getTable(name).truncate();
    std::cout << "Table '" << name << "' truncated.\n";
}

void CommandProcessor::handleDescribe(const string &stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    string tableName = strutil::afterFirstWord(stmt);
    if (tableName.empty())
        throw std::runtime_error("DESCRIBE requires a table name");

    const Database& db = databaseManager.getCurrent();
    const Table& t = db.getTable(tableName);

    ResultSet rs;
    rs.headers = { "Column", "Type", "Constraints" };

    for (const Column& col : t.getColumns()) {
        rs.rows.push_back({
            Value(col.name),
            Value(col.typeToString()),
            Value(col.constraintsToString())
        });
    }

    printResultSet(rs);
}

void CommandProcessor::handleSelect(const string &stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    Database& db = databaseManager.getCurrent();
    SelectParser parser(stmt);
    SelectQuery query = parser.parse();
    ResultSet rs;
    string err;
    if (!executeSelect(query, db, rs, err))
        throw std::runtime_error(err);

    printResultSet(rs);
}

void CommandProcessor::handleCreateTable(const string &stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    CreateTableParser parser(stmt);
    Table t = parser.parse();          // цялото парсване тук

    Database& db = databaseManager.getCurrent();
    string err;
    if (!db.createTable(t, err))
        throw std::runtime_error(err);

    std::cout << "Table '" << t.getName() << "' created.\n";
}

void CommandProcessor::handleInsert(const string &stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    InsertParser parser(stmt);
    InsertData data = parser.parse();

    Database& db = databaseManager.getCurrent();

    int inserted = 0;
    for (const std::vector<Value>& row : data.rows) {
        string err;
        if (!db.insertRow(data.tableName, data.columns, row, err))
            throw std::runtime_error(err);
        ++inserted;
    }

    std::cout << inserted << (inserted == 1 ? " row inserted.\n" : " rows inserted.\n");
}

void CommandProcessor::handleUpdate(const std::string& stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    UpdateParser parser(stmt);
    UpdateData data = parser.parse();

    Database& db = databaseManager.getCurrent();

    std::string err;
    int n = db.updateRows(data.tableName, data.setCols,
                          data.setExprs, data.whereExpr, err);
    if (n < 0)
        throw std::runtime_error(err);

    std::cout << n << (n == 1 ? " row updated.\n" : " rows updated.\n");
}

void CommandProcessor::handleDelete(const std::string& stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    DeleteParser parser(stmt);
    DeleteData data = parser.parse();

    Database& db = databaseManager.getCurrent();

    std::string err;
    int n = db.deleteRows(data.tableName, data.whereExpr, err);
    if (n < 0)
        throw std::runtime_error(err);

    std::cout << n << (n == 1 ? " row deleted.\n" : " rows deleted.\n");
}

void CommandProcessor::handleAlterTable(const std::string& stmt) {
    if (!databaseManager.hasCurrent())
        throw std::runtime_error("No database selected");

    AlterParser parser(stmt);
    AlterData data = parser.parse();

    Database& db = databaseManager.getCurrent();
    Table& t = db.getTable(data.tableName);   // хвърля грешка ако таблицата не съществува

    switch (data.kind) {
        case AlterKind::ADD_COLUMN: {
            // NOT_NULL без DEFAULT върху непразна таблица → грешка
            if (data.column.isNotNull && !data.column.defaultValue.has_value()
                && t.rowCount() > 0) {
                throw std::runtime_error(
                    "Cannot add NOT_NULL column '" + data.column.name +
                    "' without DEFAULT to a non-empty table");
                }
            t.addColumn(data.column);
            std::cout << "Column '" << data.column.name << "' added.\n";
            break;
        }
        case AlterKind::DROP_COLUMN: {
            t.dropColumn(data.columnName);
            std::cout << "Column '" << data.columnName << "' dropped.\n";
            break;
        }
        case AlterKind::MODIFY_COLUMN: {
            t.modifyColumn(data.columnName, data.column);
            std::cout << "Column '" << data.columnName << "' modified.\n";
            break;
        }
    }
}

void CommandProcessor::saveToDisk() {
    try {
        persistence::saveAll(databaseManager);
    } catch (const std::exception& e) {
        std::cout << std::format("Warning: failed to save data: {}\n", e.what());
    }
}

void CommandProcessor::loadFromDisk() {
    try {
        persistence::loadAll(databaseManager);
    } catch (const std::exception& e) {
        std::cout << std::format("Warning: failed to load data: {}\n", e.what());
    }

}

void CommandProcessor::run() {
    loadFromDisk();

    string buffer;
    string line;

    while (running) {
        std::cout << (buffer.empty() ? "minidb> " : "     -> ") << std::flush;

        if (!std::getline(std::cin, line)) break;   // EOF (Ctrl+Z) → край

        // Windows: getline оставя '\r' накрая при \r\n
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        line = stripComment(line);
        buffer += line;
        buffer += '\n';

        vector<string> statements = extractStatements(buffer);

        for (string &stmt : statements) {
            executeStatement(stmt);
            if (!running) break;   // EXIT;
        }

        if (trim(buffer).empty()) {
            buffer.clear();
        }

    }
}
