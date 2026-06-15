#include "ColumnExpr.h"
#include <string>
#include <vector>
#include <stdexcept>

Value ColumnExpr::evaluate(const Row &row, const Table &table) const {
    int idx = table.columnIndex(colName);
    if (idx == -1 && colName.find('.') == std::string::npos) {
        const std::string suffix = "." + colName;
        const std::vector<Column>& cols = table.getColumns();
        int matchIdx = -1;
        int matchCount = 0;
        for (int i = 0; i < cols.size(); i++) {
            const string& full = cols[i].name;
            if (full.size()>suffix.size() && full.compare(full.size() - suffix.size(),suffix.size(), suffix)==0) {
                matchIdx = i;
                matchCount++;
            }
        }
        if (matchCount == 1) {
            idx = matchIdx;
        } else if (matchCount > 1) {
            throw std::runtime_error("Ambiguous column name: '" + colName +
                                     "' (matches multiple tables)");
        }
    }
    if (idx == -1) {
        throw std::runtime_error("Unknown column name: '" + colName + "'");
    }
    return row[idx];
}
