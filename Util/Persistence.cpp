
#include "Persistence.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "../Database.h"
#include "../Table.h"
#include "../Column.h"
#include "../Value.h"

using json = nlohmann::json;
namespace fs = std::filesystem;


static std::string typeToStr(Type t) {
    switch (t) {
        case Type::INT:     return "INT";
        case Type::DOUBLE:  return "DOUBLE";
        case Type::BOOL:    return "BOOL";
        case Type::VARCHAR: return "VARCHAR";
        default:            return "NULL_T";
    }
}

static Type strToType(const std::string& s) {
    if (s == "INT")     return Type::INT;
    if (s == "DOUBLE")  return Type::DOUBLE;
    if (s == "BOOL")    return Type::BOOL;
    if (s == "VARCHAR") return Type::VARCHAR;
    return Type::NULL_T;
}

static json valueToJson(const Value& v) {
    json j;
    if (v.isNull()) {
        j["t"] = "NULL";
        return j;
    }
    switch (v.getType()) {
        case Type::INT:     j["t"] = "INT";     j["v"] = v.asInt();    break;
        case Type::DOUBLE:  j["t"] = "DOUBLE";  j["v"] = v.asDouble(); break;
        case Type::BOOL:    j["t"] = "BOOL";    j["v"] = v.asBool();   break;
        case Type::VARCHAR: j["t"] = "VARCHAR"; j["v"] = v.asString(); break;
        default:            j["t"] = "NULL";    break;
    }
    return j;
}

static Value jsonToValue(const json& j) {
    std::string t = j.at("t").get<std::string>();
    if (t == "NULL")    return Value::makeNull();
    if (t == "INT")     return Value(j.at("v").get<int>());
    if (t == "DOUBLE")  return Value(j.at("v").get<double>());
    if (t == "BOOL")    return Value(j.at("v").get<bool>());
    if (t == "VARCHAR") return Value(j.at("v").get<std::string>());
    return Value::makeNull();
}

static json columnToJson(const Column& col) {
    json j;
    j["name"]            = col.name;
    j["type"]            = typeToStr(col.type);
    j["varcharLength"]   = col.varcharLength;
    j["isPrimaryKey"]    = col.isPrimaryKey;
    j["isAutoIncrement"] = col.isAutoIncrement;
    j["isNotNull"]       = col.isNotNull;
    j["isUnique"]        = col.isUnique;

    if (col.defaultValue.has_value())
        j["default"] = valueToJson(col.defaultValue.value());
    else
        j["default"] = nullptr;

    if (col.checkExpr.has_value())
        j["check"] = col.checkExpr.value();
    else
        j["check"] = nullptr;

    if (col.foreignKey.has_value()) {
        json fk;
        fk["refTable"]  = col.foreignKey.value().refTable;
        fk["refColumn"] = col.foreignKey.value().refColumn;
        j["foreignKey"] = fk;
    } else {
        j["foreignKey"] = nullptr;
    }

    return j;
}

static Column columnFromJson(const json& j) {
    Column col;
    col.name            = j.at("name").get<std::string>();
    col.type            = strToType(j.at("type").get<std::string>());
    col.varcharLength   = j.at("varcharLength").get<int>();
    col.isPrimaryKey    = j.at("isPrimaryKey").get<bool>();
    col.isAutoIncrement = j.at("isAutoIncrement").get<bool>();
    col.isNotNull       = j.at("isNotNull").get<bool>();
    col.isUnique        = j.at("isUnique").get<bool>();

    if (!j.at("default").is_null())
        col.defaultValue = jsonToValue(j.at("default"));

    if (!j.at("check").is_null())
        col.checkExpr = j.at("check").get<std::string>();

    if (!j.at("foreignKey").is_null()) {
        ForeignKey fk;
        fk.refTable  = j.at("foreignKey").at("refTable").get<std::string>();
        fk.refColumn = j.at("foreignKey").at("refColumn").get<std::string>();
        col.foreignKey = fk;
    }

    return col;
}


static json tableToJson(const Table& t) {
    json j;
    j["name"]    = t.getName();
    j["autoInc"] = t.getAutoInc();

    json jCols = json::array();
    for (const Column& col : t.getColumns())
        jCols.push_back(columnToJson(col));
    j["columns"] = jCols;

    json jRows = json::array();
    for (const Row& row : t.getRows()) {
        json jrow = json::array();
        for (const Value& v : row)
            jrow.push_back(valueToJson(v));
        jRows.push_back(jrow);
    }
    j["rows"] = jRows;

    return j;
}

static Table tableFromJson(const json& j) {
    Table t(j.at("name").get<std::string>());

    for (const json& jCol : j.at("columns"))
        t.addColumnDef(columnFromJson(jCol));

    for (const json& jRow : j.at("rows")) {
        Row row;
        for (const json& jv : jRow)
            row.push_back(jsonToValue(jv));
        t.loadRow(row);
    }

    t.setAutoInc(j.at("autoInc").get<long long>());
    return t;
}

static json databaseToJson(const Database& db) {
    json j;
    j["name"] = db.getName();

    json jTables = json::array();
    for (const Table& t : db.getTables())
        jTables.push_back(tableToJson(t));
    j["tables"] = jTables;

    return j;
}

static Database databaseFromJson(const json& j) {
    Database db(j.at("name").get<std::string>());
    for (const json& jt : j.at("tables"))
        db.loadTable(tableFromJson(jt));
    return db;
}

void persistence::saveAll(const DatabaseManager& dm, const std::string& dataDir) {
    fs::create_directories(dataDir);

    for (const Database& db : dm.getDatabases()) {
        json j = databaseToJson(db);
        fs::path file = fs::path(dataDir) / (db.getName() + ".json");
        std::ofstream out(file);
        if (!out)
            throw std::runtime_error("Cannot open file for writing: " + file.string());
        out << j.dump(2);
    }
}

void persistence::loadAll(DatabaseManager& dm, const std::string& dataDir) {
    if (!fs::exists(dataDir)) return;   // първо стартиране — няма данни

    for (const fs::directory_entry& entry : fs::directory_iterator(dataDir)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".json") continue;

        std::ifstream in(entry.path());
        if (!in) continue;

        json j;
        in >> j;
        dm.addLoadedDatabase(databaseFromJson(j));
    }
}