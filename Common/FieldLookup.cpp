/*
 * src/Common/FieldLookup.cpp
 *
 * Implementation of FieldLookup which reads column/parameter metadata
 * from the information_schema using the MySQL C API.
 */

#include "FieldLookup.h"

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>

#include "Utils.h"

// Helper: escape single quotes for SQL literal usage (simple doubling)
static std::string escapeSqlLiteral(const std::string& s)
{
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\'') {
            out.push_back('\'');
            out.push_back('\'');
        }
        else {
            out.push_back(c);
        }
    }
    return out;
}


// FieldLookup implementation
FieldLookup::FieldLookup()
: mDatatypeMapper()
{
}

std::vector<FieldEntry> FieldLookup::getFields(MYSQL* db, const std::string& entityName) const
{
    if (!db) {
        throw std::runtime_error("FieldLookup::getFields: MYSQL* handle is null");
    }

    // Use DATABASE() to reference the currently selected schema (avoids dependency on Config)
    // Query the INFORMATION_SCHEMA for columns of the given table.
    const std::string escapedEntity = escapeSqlLiteral(entityName);
    std::ostringstream q;
    q << "SELECT TABLE_NAME, COLUMN_NAME, DATA_TYPE "
      << "FROM INFORMATION_SCHEMA.COLUMNS "
      << "WHERE TABLE_SCHEMA = DATABASE() "
      << "AND TABLE_NAME = '" << escapedEntity << "' "
      << "ORDER BY TABLE_NAME ASC, COLUMN_NAME ASC";

    const std::string query = q.str();

    if (mysql_query(db, query.c_str()) != 0) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("FieldLookup::getFields: mysql_query failed: ") + (err ? err : "unknown error"));
    }

    MYSQL_RES* res = mysql_store_result(db);
    if (!res) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("FieldLookup::getFields: mysql_store_result failed: ") + (err ? err : "no result"));
    }

    std::vector<FieldEntry> collection;

    // Find indices for COLUMN_NAME and DATA_TYPE
    int32_t colIdx = Common::Utils::findFieldIndexByName(res, "COLUMN_NAME");
    int32_t typeIdx = Common::Utils::findFieldIndexByName(res, "DATA_TYPE");

    // If we could not locate by name, try fallback indices
    unsigned int num_fields = mysql_num_fields(res);
    if (colIdx < 0 && num_fields > 1) colIdx = 1;      // typical position
    if (typeIdx < 0 && num_fields > 2) typeIdx = 2;    // typical position

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        const char* column = (colIdx >= 0 && static_cast<unsigned int>(colIdx) < num_fields) ? row[colIdx] : nullptr;
        const char* type   = (typeIdx >= 0 && static_cast<unsigned int>(typeIdx) < num_fields) ? row[typeIdx] : nullptr;

        std::string columnStr = column ? column : std::string();
        std::string typeStr   = type   ? type   : std::string();

        try {
            FieldEntry fe(
                columnStr,
                Common::Utils::prettify(columnStr),
                typeStr,
                mDatatypeMapper.lookupType(typeStr)
            );
            collection.push_back(std::move(fe));
        }
        catch (const std::exception& e) {
            std::cerr << "FieldLookup::getFields: Exception: " << e.what() << std::endl;
        }
    }

    mysql_free_result(res);
    return collection;
}

std::vector<FieldEntry> FieldLookup::getParameters(MYSQL* db, const std::string& entityName) const
{
    if (!db) {
        throw std::runtime_error("FieldLookup::getParameters: MYSQL* handle is null");
    }

    // Query parameters for routines (functions/procedures) in the current schema
    const std::string escapedEntity = escapeSqlLiteral(entityName);
    std::ostringstream q;
    q << "SELECT * "
      << "FROM information_schema.parameters "
      << "WHERE SPECIFIC_SCHEMA = DATABASE() "
      << "AND SPECIFIC_NAME = '" << escapedEntity << "'";

    const std::string query = q.str();

    if (mysql_query(db, query.c_str()) != 0) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("FieldLookup::getParameters: mysql_query failed: ") + (err ? err : "unknown error"));
    }

    MYSQL_RES* res = mysql_store_result(db);
    if (!res) {
        const char* err = mysql_error(db);
        throw std::runtime_error(std::string("FieldLookup::getParameters: mysql_store_result failed: ") + (err ? err : "no result"));
    }

    std::vector<FieldEntry> collection;

    // Locate PARAMETER_NAME and DATA_TYPE columns
    int32_t paramIdx = Common::Utils::findFieldIndexByName(res, "PARAMETER_NAME");
    int32_t typeIdx  = Common::Utils::findFieldIndexByName(res, "DATA_TYPE");

    unsigned int num_fields = mysql_num_fields(res);
    if (paramIdx < 0 && num_fields > 0) paramIdx = 0;
    if (typeIdx  < 0 && num_fields > 1) typeIdx  = 1;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        const char* column = (paramIdx >= 0 && static_cast<unsigned int>(paramIdx) < num_fields) ? row[paramIdx] : nullptr;
        const char* type   = (typeIdx  >= 0 && static_cast<unsigned int>(typeIdx)  < num_fields) ? row[typeIdx]  : nullptr;

        std::string columnStr = column ? column : std::string();
        std::string typeStr   = type   ? type   : std::string();

        try {
            collection.emplace_back(
                columnStr,
                Common::Utils::prettify(columnStr),
                typeStr,
                mDatatypeMapper.lookupType(typeStr)
            );
        }
        catch (const std::exception& e) {
            std::cerr << "FieldLookup::getParameters: Exception: " << e.what() << std::endl;
        }
    }

    mysql_free_result(res);
    return collection;
}
