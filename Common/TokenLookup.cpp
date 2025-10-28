
#include "TokenLookup.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>

#include "Utils.h"


// Implementation of TokenLookup using the MySQL C API.
std::vector<TokenEntity> TokenLookup::getTokens(MYSQL* db, const std::string& database, const std::string& table) const
{
    if (db == nullptr) {
        throw std::runtime_error("TokenLookup::getTokens: MYSQL* handle is null");
    }

    std::vector<TokenEntity> tokens;

    // Build the query: SELECT * FROM database.table ORDER BY id ASC
    std::ostringstream q;
    q << "SELECT * FROM " << database << "." << table << " ORDER BY id ASC";
    const std::string query = q.str();
    //std::cout << "Executing query: " << query << std::endl;

    if (mysql_query(db, query.c_str()) != 0) {
        const char* err = mysql_error(db);
        //throw std::runtime_error(std::string("TokenLookup::getTokens: mysql_query failed: ") + (err ? err : "unknown error"));
        std::cout << "TokenLookup::getTokens: mysql_query failed: " << (err ? err : "unknown error") << std::endl;
        return tokens;
    }

    MYSQL_RES* res = mysql_store_result(db);
    if (!res) {
        const char* err = mysql_error(db);
        //throw std::runtime_error(std::string("TokenLookup::getTokens: mysql_store_result failed: ") + (err ? err : "no result"));
        std::cout << "TokenLookup::getTokens: mysql_store_result failed: " << (err ? err : "no result") << std::endl;
        return tokens;
    }

    int idIdx = Common::Utils::findFieldIndexByName(res, "id");
    int tokenIdx = Common::Utils::findFieldIndexByName(res, "token");

    if (idIdx < 0 || tokenIdx < 0) {
        // If the expected columns are not present, free result and throw.
        mysql_free_result(res);
        //throw std::runtime_error("TokenLookup::getTokens: required columns 'id' and/or 'token' not found in result");
        std::cout << "TokenLookup::getTokens: required columns 'id' and/or 'token' not found in table '" << table << "'" << std::endl;
        return tokens;
    }

    // Iterate rows and populate TokenEntity vector
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        // Note: row is an array of C-strings; fields may be NULL.
        const char* idStr = row[idIdx];
        const char* tokenStr = row[tokenIdx];

        int id = 0;
        if (idStr) {
            // Use strtol to convert safely
            char* endptr = nullptr;
            long val = std::strtol(idStr, &endptr, 10);
            if (endptr != idStr) {
                id = static_cast<int>(val);
            }
            else {
                // fallback if conversion failed
                id = 0;
            }
        }

        std::string token = tokenStr ? tokenStr : std::string();

        tokens.emplace_back(id, std::move(token));
    }

    mysql_free_result(res);
    return tokens;
}
