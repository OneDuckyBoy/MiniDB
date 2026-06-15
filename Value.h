

#ifndef MINIDB_VALUE_H
#define MINIDB_VALUE_H

#include <string>
#include <variant>
using std::string;

enum class Type { NULL_T, INT, DOUBLE, BOOL, VARCHAR };

class Value {
public:                     // std::monostate - играе ролята на null
        using Storage = std::variant<std::monostate, int, double, bool, string>;
private:
    Storage data;
public:
    Value(): data(std::monostate{}){}
    explicit Value(int i): data(i){}
    explicit Value(double d):data(d){}
    explicit Value(bool b): data(b){}
    explicit Value(const char* str):data(string(str)){}
    explicit Value(string str): data(std::move(str)) {}
    //explicit от една страна за да е по-правилно да няма имплицитни конветации + clion ме дразни да ги сложа : )

    static Value makeNull() ;

    //clion said so : )
    //също така или иначе няма да я викам без причина, така че пак става :Д
    [[nodiscard]] bool isNull() const;
    [[nodiscard]] Type getType() const;

    [[nodiscard]] int asInt() const ;
    [[nodiscard]] double asDouble() const ;
    [[nodiscard]] bool asBool() const ;
    [[nodiscard]] const string& asString() const ;


    [[nodiscard]] bool isNumeric() const ;

    [[nodiscard]] double numericAsDouble() const ;

    [[nodiscard]] string toString() const;
    [[nodiscard]] int compare(const Value& other) const;
    [[nodiscard]] bool equals(const Value& other) const;


};



//clion things I don't know about yet
#endif //MINIDB_VALUE_H