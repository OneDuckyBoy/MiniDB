
#ifndef MINIDB_TABLE_H
#define MINIDB_TABLE_H

#include "Value.h"
#include "Column.h"
#include <vector>

#include <algorithm>
#include <memory>

// #include "Expressions/Expression.h"
class Expression;
using ExprPtr = std::unique_ptr<Expression>;
using std::vector;

using Row = vector<Value>;

class Table {
private:
    string name;
    vector<Row> rows;
    vector<Column> cols;
    long long autoIncCounter = 0;
public:
    Table()= default;

    explicit Table(string n):name(std::move(n)){}

    [[nodiscard]] const string&         getName() const { return name; }
    [[nodiscard]] const vector<Column>& getColumns() const { return cols; }
    [[nodiscard]] const vector<Row>&    getRows() const { return rows; }
    [[nodiscard]] size_t rowCount() const { return rows.size(); }

    [[nodiscard]] int columnIndex(const string& colName) const;

    [[nodiscard]] const Column& getColumn(const std::string& colName) const;

    //rename table
    void setName(const string& n) ;

    //при създаване на таблиците
    void addColumnDef(const Column& col);

    //при променяне на таблиците (трябва да се добавят празните/default клетки в редовете)
    void addColumn(const Column& col);

    void dropColumn(const std::string& colName);

    bool insertRow(const std::vector<std::string>& colNames,
                      const Row& values,
                      std::string& err);
    // за когато се вика без колони
    bool insertRow(const Row& values,
                      std::string& err);

    //това е за като зареждам от файл за по-бързо, понеже се очаква
    void loadRow(const Row& row);

    template <typename Pred>
    int deleteRows(Pred pred) ;

    void truncate() ;


    bool validateRow(const Row &currentRow,const Row *skipRow,string &err)  const ;

    template <typename Pred, typename FkCheck>
   int updateRows(const std::vector<std::string>& setCols,   // кои колони
              const std::vector<ExprPtr>& setExprs,       // изрази (по ред на setCols)
              Pred pred,                                   // WHERE
              FkCheck fkCheck,                             // FK проверка (от Database)
              std::string& err);

    void describe() const;


    [[nodiscard]] long long getAutoInc() const;
    void setAutoInc(long long v) ;


    void modifyColumn(const std::string& colName, const Column& newCol);


    static Value convertValue(const Value& v, Type targetType);

    bool applySetExprs(Row& candidate,
                           const Row& oldRow,
                           const std::vector<int>& setIdx,
                           const std::vector<std::string>& setCols,
                           const std::vector<ExprPtr>& setExprs,
                           std::string& err) const;

        bool buildRow(const std::vector<std::string>& colNames,
                  const Row& values,
                  Row& outRow,
                  long long& nextAutoInc,
                  std::string& err) const;
    bool appendValidated(const Row& fullRow, long long committedAutoInc, std::string& err);
};

template<typename Pred>
int Table::deleteRows(Pred pred) {
    const int before = static_cast<int>(rows.size());
    rows.erase(std::remove_if(rows.begin(), rows.end(), pred), rows.end());
    return before - static_cast<int>(rows.size());
}

template<typename Pred, typename FkCheck>
int Table::updateRows(const std::vector<std::string> &setCols,
                      const std::vector<ExprPtr> &setExprs,
                      Pred pred,
                      FkCheck fkCheck,
                      std::string &err) {
    if (setCols.size() != setExprs.size()) {
        err = "SET column count doesn't match expression count";
        return -1;
    }

    std::vector<int> setIdx;
    for (const std::string& cname : setCols) {
        int idx = columnIndex(cname);
        if (idx == -1) {
            err = "Unknown column '" + cname + "'";
            return -1;
        }
        setIdx.push_back(idx);
    }

    int updated = 0;
    for (Row& row : rows) {
        if (!pred(row)) continue;

        Row candidate = row;

        if (!applySetExprs(candidate, row, setIdx, setCols, setExprs, err)) {
            return -1;
        }
        if (!validateRow(candidate, &row, err)) {
            return -1;
        }
        if (!fkCheck(candidate, err)) {
            return -1;
        }
        row = candidate;
        updated++;
    }

    return updated;
}
#endif //MINIDB_TABLE_H
