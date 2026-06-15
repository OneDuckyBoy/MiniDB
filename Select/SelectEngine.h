#ifndef MINIDB_SELECTENGINE_H
#define MINIDB_SELECTENGINE_H

#include "SelectQuery.h"
#include "ResultSet.h"
#include "../Database.h"
#include <string>

bool executeSelect(const SelectQuery& query,
                   const Database& db,
                   ResultSet& out,
                   string& err);


#endif //MINIDB_SELECTENGINE_H