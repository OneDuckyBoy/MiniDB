cmake_minimum_required(VERSION 4.0)
project(MiniDB)

set(CMAKE_CXX_STANDARD 23)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

add_executable(MiniDB main.cpp
        Value.cpp
        Value.h
        Column.cpp
        Column.h
        Column.h
        Table.cpp
        Table.h
        Expressions/Expression.h
        Expressions/LiteralExpr.cpp
        Expressions/LiteralExpr.h
        Expressions/ColumnExpr.cpp
        Expressions/ColumnExpr.h
        Expressions/BinaryOpExpr.cpp
        Expressions/BinaryOpExpr.h
        Expressions/UnaryOpExpr.cpp
        Expressions/UnaryOpExpr.h
        Expressions/BetweenExpr.cpp
        Expressions/BetweenExpr.h
        Expressions/FunctionExpr.cpp
        Expressions/FunctionExpr.h
        Expressions/Token.h
        Expressions/Tokenizer.cpp
        Expressions/Tokenizer.h
        Expressions/Parser.cpp
        Expressions/Parser.h
        Database.cpp
        Database.h
        DatabaseManager.cpp
        DatabaseManager.h
        Select/SelectQuery.h
        Select/ResultSet.cpp
        Select/ResultSet.h
        Select/SelectEngine.cpp
        Select/SelectEngine.h
        Select/SelectParser.cpp
        Select/SelectParser.h
        Commands/CommandProcessor.cpp
        Commands/CommandProcessor.h
        Util/StringUtil.h
        Commands/CreateTableParser.cpp
        Commands/CreateTableParser.h
        Commands/InsertParser.cpp
        Commands/InsertParser.h
        Commands/ParserBase.cpp
        Commands/ParserBase.h
        Commands/UpdateParser.cpp
        Commands/UpdateParser.h
        Commands/DeleteParser.cpp
        Commands/DeleteParser.h
        Commands/AlterParser.cpp
        Commands/AlterParser.h
        Util/Persistence.cpp
        Util/Persistence.h
)

target_link_libraries(MiniDB PRIVATE nlohmann_json::nlohmann_json)

target_link_options(MiniDB PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--allow-multiple-definition)