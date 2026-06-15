#ifndef MINIDB_EXPRESSION_H
#define MINIDB_EXPRESSION_H

#include <memory>
#include "../Value.h"
#include "../Table.h"



class Expression {
public:
    virtual ~Expression() = default;

    // Оценява израза за конкретен ред и връща стойност.
    // table трябва, за да намираме индекса на колона по име.
    [[nodiscard]] virtual Value evaluate(const Row& row, const Table& table) const = 0;
};

using ExprPtr = std::unique_ptr<Expression>;

#endif //MINIDB_EXPRESSION_H