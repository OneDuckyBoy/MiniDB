#include "FunctionExpr.h"
#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <cmath>
#include "../Util/StringUtil.h"

Value FunctionExpr::evaluate(const Row &row, const Table &table) const {
    auto requireArgs = [&](size_t n) {
        if (args.size() != n)
            throw std::runtime_error(
                name + " expects " + std::to_string(n) + " argument(s)");
    };
    if (name == "IFNULL") {
        requireArgs(2);
        Value a = args[0]->evaluate(row, table);
        if (a.isNull())
            //първият е нъл, връща втория
                return args[1]->evaluate(row, table);
        return a;// не е нъл :D
    }

    //one arg functions
    if (name == "UPPER" ||name=="LOWER"     || name == "LENGTH" ||
        name == "SQRT"  || name == "ABS"    || name == "ROUND"  ||
        name == "CEIL"  || name == "FLOOR"  || name == "TRIM"
        ) {
        // ROUND може да е с 1, или два аргумента, тк че после ще го гледам
        if (name != "ROUND") requireArgs(1);

        Value arg = args[0]->evaluate(row, table);


        if (arg.isNull()) return Value::makeNull();

        if (name == "UPPER") {return Value(strutil::toUpperCopy(arg.asString()));}

        if (name == "LOWER") {
            string s = arg.asString();
            std::transform(s.begin(), s.end(), s.begin(),
                [](unsigned char c){ return std::tolower(c); });
            return Value(s);
        }

        if (name == "LENGTH") {
            return Value(static_cast<int>(arg.asString().size()));
        }

        if (name == "SQRT") {
            if (!arg.isNumeric())
                throw std::runtime_error("SQRT needs a number");
            return Value(std::sqrt(arg.numericAsDouble()));
        }

        if (name == "ABS") {
            if (!arg.isNumeric())
                throw std::runtime_error("ABS needs a number");

            if (arg.getType() == Type::INT)
                return Value(std::abs(arg.asInt()));
            return Value(std::abs(arg.numericAsDouble()));
        }

        if (name == "CEIL") {
            if (!arg.isNumeric())
                throw std::runtime_error("CEIL needs a number");
            // връща цяло число (INT), както в примера: CEIL(3.2) -> 4
            return Value(static_cast<int>(std::ceil(arg.numericAsDouble())));
        }


        if (name == "FLOOR") {
            if (!arg.isNumeric())
                throw std::runtime_error("FLOOR needs a number");
            return Value(static_cast<int>(std::floor(arg.numericAsDouble())));
        }

        if (name=="TRIM") {
            string s = arg.asString();
            size_t start = s.find_first_not_of(" \t\n\r\f\v");
            if (start == string::npos) return Value(string(""));
            size_t end = s.find_last_not_of(" \t\n\r\f\v");
            return Value(s.substr(start, end - start + 1));
        }

        // finally time for the ROUND :D
        if (name == "ROUND") {
            if (args.size() != 1 && args.size() != 2)
                throw std::runtime_error("ROUND expects 1 or 2 arguments");
            if (!arg.isNumeric())
                throw std::runtime_error("ROUND needs a number");

            int digits = 0;
            if (args.size() == 2) {
                Value d = args[1]->evaluate(row, table);
                if (d.isNull()) return Value::makeNull();
                digits = d.asInt();
            }

            double factor = std::pow(10.0, digits);
            double res = std::round(arg.numericAsDouble() * factor) / factor;
            return Value(res);
        }

        }

    if (name == "POWER") {
        requireArgs(2);
        Value base = args[0]->evaluate(row, table);
        Value exponent = args[1]->evaluate(row, table);
        if (base.isNull() || exponent.isNull()) return Value::makeNull();
        if (!base.isNumeric() || !exponent.isNumeric())
            throw std::runtime_error("POWER needs numbers");
        return Value(std::pow(base.numericAsDouble(), exponent.numericAsDouble()));
    }
    if (name == "MOD") {
        requireArgs(2);
        Value a = args[0]->evaluate(row, table);
        Value b = args[1]->evaluate(row, table);
        if (a.isNull() || b.isNull()) return Value::makeNull();
        if (!a.isNumeric() || !b.isNumeric())
            throw std::runtime_error("MOD needs a numbers");
        int bi = b.asInt();
        if (bi==0) throw std::runtime_error("MOD by zero");
        return Value(a.asInt() % bi);
    }

    if (name == "SUBSTRING") {
        requireArgs(3);
        Value strV = args[0]->evaluate(row, table);
        Value startSubstrV = args[1]->evaluate(row, table);
        Value lenSubstrV = args[2]->evaluate(row, table);
        if (strV.isNull() || startSubstrV.isNull() || lenSubstrV.isNull()) {
            return Value::makeNull();
        }
        string s = strV.asString();
        int start = startSubstrV.asInt() - 1;
        // в sql заявките ппцп се базират на 1 за начална стойност, а не 0
        int len = lenSubstrV.asInt();

        if (start < 0 || len < 0 || start > static_cast<int>(s.size()))
            return Value(string(""));

        size_t from = static_cast<size_t>(start);
        return Value(s.substr(from, static_cast<size_t>(len)));
    }

    if (name == "REPLACE") {
        requireArgs(3);
        Value startV = args[0]->evaluate(row, table);
        Value oldV = args[1]->evaluate(row, table);
        Value newV = args[2]->evaluate(row, table);
        if (startV.isNull() || oldV.isNull() || newV.isNull())
            return Value::makeNull();

        string start = startV.asString();
        string oldStr = oldV.asString();
        string newStr = newV.asString();

        if (oldStr.empty()) return Value(start);   // няма какво да заменяме : )

        string result;
        size_t pos = 0;
        while (true) {
            size_t found = start.find(oldStr, pos);
            if (found == string::npos) {
                result += start.substr(pos);
                break;
            }
            result += start.substr(pos, found - pos);
            result += newStr;
            pos = found + oldStr.size();
        }
        return Value(result);
    }

    if (name == "CONCAT") {
        if (args.size() < 2)
            throw std::runtime_error("CONCAT expects at least 2 arguments");
        std::string result;
        for (const ExprPtr& a : args) {
            Value v = a->evaluate(row, table);
            if (v.isNull()) return Value::makeNull(); // ако има нъл, вс става нъл : /
            result += v.toString();
        }
        return Value(result);
    }

    throw std::runtime_error("Unknown function: " + name);
}
