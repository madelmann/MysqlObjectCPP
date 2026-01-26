#pragma once

// Standard library
#include <mariadb/mysql.h>
#include <sstream>
#include <string>
#include <vector>

// Project includes
#include "DatatypeMapper.h"

/// FieldEntry
///
/// Represents a database field/parameter entry with both real (DB) and
/// pretty (generated-code) names and types.
class FieldEntry
{
   public:

      std::string PrettyName;
      std::string PrettyType;
      std::string RealName;
      std::string RealType;

      FieldEntry() = default;
      FieldEntry( const std::string& realName, const std::string& prettyName, const std::string& realType, const std::string& prettyType )
         : PrettyName( prettyName )
         , PrettyType( prettyType )
         , RealName( realName )
         , RealType( realType )
      {}

      bool operator==( const FieldEntry& other ) const
      {
         return RealName == other.RealName;
      }

      bool operator==( const std::string& realName ) const
      {
         return RealName == realName;
      }

      std::string toString() const
      {
         std::ostringstream ss;
         ss << "FieldEntry { 'RealName': '" << RealName << "', 'PrettyName': '" << PrettyName << "', 'RealType': '" << RealType
            << "', 'PrettyType': '" << PrettyType << "' }";
         return ss.str();
      }
};

/// FieldLookup
///
/// Helper to read field definitions and stored procedure/function parameters
/// from the INFORMATION_SCHEMA via a MySQL connection handle. Methods will
/// throw std::runtime_error on MySQL or parsing errors.
class FieldLookup
{
   public:

      FieldLookup();
      ~FieldLookup() = default;

      // Non-copyable to match typical resource-like helpers (optional tweak)
      FieldLookup( const FieldLookup& )            = delete;
      FieldLookup& operator=( const FieldLookup& ) = delete;

      // Movable
      FieldLookup( FieldLookup&& ) noexcept            = default;
      FieldLookup& operator=( FieldLookup&& ) noexcept = default;

      /// Retrieve columns for the given entity/table from information_schema.columns.
      /// Parameters:
      ///  - db: a valid, connected MYSQL* handle (must not be null)
      ///  - entityName: the table name to query
      ///
      /// Returns a vector of FieldEntry with pretty names and mapped types.
      /// Throws std::runtime_error on MySQL errors.
      std::vector<FieldEntry> getFields( MYSQL* db, const std::string& entityName ) const;

      /// Retrieve parameters for the given routine (function/procedure) from
      /// information_schema.parameters.
      std::vector<FieldEntry> getParameters( MYSQL* db, const std::string& entityName ) const;

   private:

      // Maps database data types to the project's pretty types.
      DatatypeMapper mDatatypeMapper;
};
