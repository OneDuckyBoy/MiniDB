#include "SelectEngine.h"

#include "../Expressions/Parser.h"
#include <algorithm>

static bool isAggregateQuery(const SelectQuery& q) {
    if (!q.groupBy.empty()) return true;
    for (const SelectItem& it : q.items) {
        if (it.agg != AggKind::NONE) return true;
    }
    return false;
}

static Value computeAggregate(const SelectItem& item,
                              const vector<Row>& group,
                              const Table& table) {
    // COUNT(*) -> брои всички редове в групата
    if (item.agg == AggKind::COUNT && item.countStar) {
        return Value(static_cast<int>(group.size()));
    }

    // всичко без null стойности
    vector<Value> vals;
    for (const Row& r : group) {
        Value v = item.expr->evaluate(r, table);
        if (!v.isNull()) vals.push_back(v);
    }

    switch (item.agg) {
        case AggKind::COUNT:
            return Value(static_cast<int>(vals.size()));

        case AggKind::SUM: {
            double sum = 0.0;
            for (const Value& v : vals) sum += v.numericAsDouble();
            return Value(sum);
        }

        case AggKind::AVG: {
            if (vals.empty()) return Value::makeNull();
            double sum = 0.0;
            for (const Value& v : vals) sum += v.numericAsDouble();
            return Value(sum / static_cast<double>(vals.size()));
        }

        case AggKind::MIN: {
            if (vals.empty()) return Value::makeNull();
            Value best = vals[0];
            for (size_t i = 1; i < vals.size(); ++i) {
                if (vals[i].compare(best) < 0) best = vals[i];
            }
            return best;
        }

        case AggKind::MAX: {
            if (vals.empty()) return Value::makeNull();
            Value best = vals[0];
            for (size_t i = 1; i < vals.size(); ++i) {
                if (vals[i].compare(best) > 0) best = vals[i];
            }
            return best;
        }

        default:
            throw std::runtime_error("computeAggregate called on non-aggregate");
    }
}



//I blame HAVING for this Hamalian way to do this...
//начина по който правя нещата сега агрегатите няма да работят с having и трябва да ги прекомпютна
//реално може да се оправи да е правилно, но понеже е само за това и
//понеже не знам дали ми се занимава да го оправям за един case, просто така ще си реша проблема :D   :,D


static string substituteAggregates(const string& havingText,
                                   const vector<Row>& group,
                                   const Table& table) {

    static const vector<std::pair<string, AggKind>> aggNames={
        {"COUNT", AggKind::COUNT},
        {"SUM",   AggKind::SUM},
        {"AVG",   AggKind::AVG},
        {"MIN",   AggKind::MIN},
        {"MAX",   AggKind::MAX},
    };

    string result;
    size_t i = 0;
    const size_t n = havingText.size();

    while (i < n) {
        bool matched = false;

        for (const auto& [aggName, aggKind] : aggNames) {
            size_t len = aggName.length();
            if (i + len > n) continue;

            bool same = true;

            for (size_t k = 0; k < len; ++k) {
                if (toupper( havingText[i + k]) != aggName[k]) {
                    same = false;
                    break;
                }
            }
            if (!same) {
                continue;
            }

            size_t j = i+len;
            while (j < n && std::isspace(static_cast<unsigned char>(havingText[j]))) j++;

            if (j >= n || havingText[j] != '(') continue;

            //търсим си ), като се гледа за вътрешни скоби дали има
            int depth = 0;
            size_t argStart = j+1;
            size_t k = j;
            for (; k < n; ++k) {
                if (havingText[k] == '(') depth++;
                else if (havingText[k] == ')') { depth--; if (depth == 0) break; }
            }
            if (k >= n) continue;

            string inside = havingText.substr(argStart, k - argStart);

            SelectItem item;
            item.agg = aggKind;
            size_t start = inside.find_first_not_of(" \t");
            size_t end = inside.find_last_not_of(" \t");
            string innerTrim = (start == string::npos) ? "" : inside.substr(start, end - start + 1);


            if (aggKind == AggKind::COUNT && innerTrim == "*") {
                item.countStar = true;
            } else {
                item.expr = parseExpression(innerTrim);
            }

            Value aggVal = computeAggregate(item, group, table);

            if (aggVal.isNull()) {
                result += "NULL";
            } else if (aggVal.getType() == Type::VARCHAR) {
                result += "'" + aggVal.asString() + "'";
            } else {
                result += aggVal.toString();
            }

            i = k+1;
            matched = true;
            break;

        }

    if (!matched) {
        result +=havingText[i];
        i++;
    }


    }
    return result;
}



static string groupKey(const SelectQuery& q, const Row& row, const Table& table) {
    string key;
    for (const ExprPtr& g : q.groupBy) {
        Value v = g->evaluate(row, table);
        key += v.isNull() ? "\x01NULL\x01" : v.toString();
        key += "\x02";
    }
    return key;
}

static bool executeSimple(const SelectQuery& query,
                          const Table& table,
                          vector<Row>& filteredRows,
                          ResultSet& out,
                          string& err) {
    //headers
    if (query.selectAll) {
        for (const Column& col:table.getColumns()) {
            out.headers.push_back(col.name);
        }
    }else {
        for (const SelectItem& item : query.items) {
            out.headers.push_back(item.alias.empty()? item.originalText:item.alias);
        }
    }

    // ORDER BY
    if (!query.orderBy.empty()) {
        std::sort(filteredRows.begin(), filteredRows.end(),
            [&](const Row& lhs, const Row& rhs) {
                for (const OrderItem& oi : query.orderBy) {
                    Value vLhs = oi.expr->evaluate(lhs, table);
                    Value vRhs = oi.expr->evaluate(rhs, table);
                    int cmp = vLhs.compare(vRhs);
                    if (cmp!=0) {
                        return oi.descending ? cmp > 0 : cmp < 0;
                    }
                }
                return false;
            }
        );
    }

    //OFFSET
    size_t startIdx = 0;
    if (query.hasOffset) {
        startIdx = query.offset;
    }
    if (startIdx > filteredRows.size()) startIdx = filteredRows.size();


    //LIMIT
    size_t endIdx = filteredRows.size();
    if (query.hasLimit && query.limit>=0) {
        size_t limEnd = startIdx + query.limit;
        if (limEnd < filteredRows.size()) {
            endIdx = limEnd;
        }
    }

    //запазвам само на редовете между OFFSET и LIMIT
    for (size_t i = startIdx; i < endIdx; ++i) {
        const Row& row = filteredRows[i];
        vector<Value> outRow;

        if (query.selectAll) {
            outRow = row;
        } else {
            for (const SelectItem& item : query.items) {
                try {
                    outRow.push_back(item.expr->evaluate(row, table));
                } catch (const std::exception& e) {
                    err = string("SELECT expr error: ") + e.what();
                    return false;
                }
            }
        }
        out.rows.push_back(std::move(outRow));
    }
    return true;
}

static bool executeAggregate(const SelectQuery& query,
                             const Table& table,
                             const vector<Row>& filteredRows,
                             ResultSet& out,
                             string& err) {
    // headers
    for (const SelectItem& item : query.items)
        out.headers.push_back(item.alias.empty() ? item.originalText : item.alias);

    //GROUP BY
    vector<string>      keys;
    vector<vector<Row>> groups;

    if (query.groupBy.empty()) {
        // няма GROUP BY -> цялата таблица е една група
        groups.push_back(filteredRows);
        keys.emplace_back("");
    } else {
        for (const Row& row : filteredRows) {
            string key = groupKey(query, row, table);
            int found = -1;
            for (size_t i = 0; i < keys.size(); ++i) {
                if (keys[i] == key) { found = static_cast<int>(i); break; }
            }
            if (found == -1) {
                keys.push_back(key);
                groups.push_back(vector<Row>{row});
            } else {
                groups[found].push_back(row);
            }
        }
    }


    //за всяка група по ред
    for (const vector<Row>& group : groups) {
        // HAVING
        if (query.hasHaving) {
            try {
                string clean = substituteAggregates(query.havingText, group, table);
                ExprPtr hexpr = parseExpression(clean);
                Value cond = hexpr->evaluate(group.front(), table);
                if (cond.getType() != Type::BOOL || !cond.asBool()) continue;
            } catch (const std::exception& e) {
                err = string("HAVING error: ") + e.what();
                return false;
            }
        }

        vector<Value> outRow;
        for (const SelectItem& item : query.items) {
            if (item.agg != AggKind::NONE) {
                outRow.push_back(computeAggregate(item, group, table));
            } else {
                // не-агрегатна колона -> трябва да е GROUP BY колона
                outRow.push_back(item.expr->evaluate(group.front(), table));
            }
        }
        out.rows.push_back(std::move(outRow));
    }
    return true;
}

static Table buildJoinedTable(const SelectQuery& query, const Database& db) {
    const Table& left = db.getTable(query.fromTable);
    const Table& right = db.getTable(query.joinTable);

    const string la = query.fromAlias.empty()? query.fromTable : query.fromAlias;
    const string ra = query.joinAlias.empty() ? query.joinTable : query.joinAlias;
    Table joined("__joined__");
    for (const Column& col: left.getColumns()) {
        Column nc = col;
        nc.name = la+"."+nc.name;
        nc.isPrimaryKey = false;
        nc.isAutoIncrement = false;
        nc.isUnique = false;
        nc.foreignKey.reset();
        joined.addColumn(nc);
    }
    for (const Column& col : right.getColumns()) {
        Column nc = col;
        nc.name = ra + "." + col.name;
        nc.isPrimaryKey = false;
        nc.isAutoIncrement = false;
        nc.isUnique = false;
        nc.foreignKey.reset();
        joined.addColumn(nc);
    }

    for (const Row& lRow: left.getRows()) {
        for (const Row& rRow: right.getRows()) {
            Row merged;
            merged.reserve(lRow.size() + rRow.size());
            merged.insert(merged.end(), lRow.begin(), lRow.end());
            merged.insert(merged.end(), rRow.begin(), rRow.end());

            if (query.joinCondition) {
                Value cond = query.joinCondition->evaluate(merged, joined);
                if (!(cond.getType() == Type::BOOL && cond.asBool())) {
                    continue;
                }
            }
            joined.loadRow(merged);
        }
    }
    return joined;
}

bool executeSelect(const SelectQuery &query, const Database &db, ResultSet &out, string &err) {

    out.headers.clear();
    out.rows.clear();

    //FROM
    if (!db.hasTable(query.fromTable)) {
        err = "Table '" + query.fromTable + "' does not exist";
        return false;
    }

    if (query.hasJoin && !db.hasTable(query.joinTable)) {
        err = "Table '" + query.joinTable + "' does not exist";
        return false;
    }

    //ако има join я ползваме, иначе не ;)
    Table joinedStorage("__joined__");
    if (query.hasJoin) {
        try {
            joinedStorage = buildJoinedTable(query, db);
        } catch (const std::exception& e) {
            err = string("JOIN error: ") + e.what();
            return false;
        }
    }



    // ако има join, работим по join-натата таблица
    const Table& table = query.hasJoin ? joinedStorage : db.getTable(query.fromTable);

    //WHERE
    vector<Row> filteredRows;
    for (const Row& row: table.getRows()) {
        if (query.whereExpr) {
            try {
                Value cond = query.whereExpr->evaluate(row, table);
                if (cond.getType()!= Type::BOOL ||!cond.asBool()) continue;
            }catch (std::exception& e) {
                err = string("WHERE error: ") + e.what();
                return false;
            }

        }
        filteredRows.push_back(row);
    }

    //headers



    if (isAggregateQuery(query)) {
        return executeAggregate(query, table, filteredRows, out, err);
    } else {
        return executeSimple(query, table, filteredRows, out, err);
    }

}
