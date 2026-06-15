#ifndef MINIDB_PERSISTENCE_H
#define MINIDB_PERSISTENCE_H

#include "../DatabaseManager.h"
#include <string>
namespace persistence {
    // Записва всички бази в data/<dbname>.json
    void saveAll(const DatabaseManager& dm, const std::string& dataDir = "data");

    // Чете всички data/*.json в DatabaseManager
    void loadAll(DatabaseManager& dm, const std::string& dataDir = "data");
}


#endif //MINIDB_PERSISTENCE_H