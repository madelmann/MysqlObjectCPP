#include "TokenLookup.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <sstream>

// Implementation of TokenLookup using the MySQL C API.
std::vector<TokenEntity> TokenLookup::getTokens(MYSQL* db, const std::string& database, const std::string& table) const
{
    if (db == nullptr) {
        throw std::runtime_error("TokenLookup::getTokens: MYSQL* handle is null");
    }

    // Build the query: SELECT * FROM database.table ORDER BY id ASC
    std::ostringstream q;
    q << "SELECT * FROM " << database << "." << table << " ORDER BY id ASC";
    const std::string query = q.str();

    if (mysql_query(db, query.c_str()) != 0) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("TokenLookup::getTokens: mysql_query failed: ") + (err ? err : "unknown error"));
    }

    MYSQL_RES* res = mysql_store_result(db);
    if (!res) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("TokenLookup::getTokens: mysql_store_result failed: ") + (err ? err : "no result"));
    }

    std::vector<TokenEntity> tokens;

    // Find indices for the columns "id" and "token"
    unsigned int num_fields = mysql_num_fields(res);
    MYSQL_FIELD* fields = mysql_fetch_fields(res);

    int idIdx = -1;
    int tokenIdx = -1;

    for (unsigned int i = 0; i < num_fields; ++i) {
        const char* fname = fields[i].name ? fields[i].name : "";
        std::string lname(fname);
        std::transform(lname.begin(), lname.end(), lname.begin(), [](unsigned char c){ return std::tolower(c); });

        if (lname == "id") {
            idIdx = static_cast<int>(i);
        } else if (lname == "token") {
            tokenIdx = static_cast<int>(i);
        }
    }

    if (idIdx < 0 || tokenIdx < 0) {
        // If the expected columns are not present, free result and throw.
        mysql_free_result(res);
        throw std::runtime_error("TokenLookup::getTokens: required columns 'id' and/or 'token' not found in result");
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
            } else {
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
