#ifndef MINIDB_STRINGUTIL_H
#define MINIDB_STRINGUTIL_H

#include <string>
#include <sstream>
#include <cctype>
namespace strutil {

    inline std::string toUpperCopy(std::string s) {
        for (char& c : s)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return s;
    }

    inline std::string trim(const std::string& s) {
        size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    inline std::string firstWord(const std::string& s) {
        std::istringstream iss(s);
        std::string w;
        iss >> w;
        return toUpperCopy(w);
    }
    inline std::string afterFirstWord(const std::string& s) {
        std::istringstream iss(s);
        std::string first;
        iss >> first;                    // прескачам командата
        std::string rest;
        std::getline(iss, rest);         // остатъкът от реда
        return trim(rest);
    }

}


#endif //MINIDB_STRINGUTIL_H