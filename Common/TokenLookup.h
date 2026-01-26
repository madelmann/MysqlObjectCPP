#pragma once

// Standard library
#include <mariadb/mysql.h>
#include <stdexcept>
#include <string>
#include <vector>

/// TokenEntity
///
/// Represents a single row from a token lookup table (id, token).
struct TokenEntity
{
      TokenEntity() = default;
      TokenEntity( int32_t id_, std::string token_ )
         : Id( id_ )
         , Token( std::move( token_ ) )
      {}

      int32_t     Id = 0;
      std::string Token;
};

/// TokenLookup
///
/// Helper for loading token rows from a MySQL table. The implementation
/// uses the MySQL C API and will throw std::runtime_error on errors.
class TokenLookup
{
   public:

      TokenLookup()  = default;
      ~TokenLookup() = default;

      // Non-copyable (matches other filesystem-like helpers in the project)
      TokenLookup( const TokenLookup& )            = delete;
      TokenLookup& operator=( const TokenLookup& ) = delete;

      // Movable
      TokenLookup( TokenLookup&& ) noexcept            = default;
      TokenLookup& operator=( TokenLookup&& ) noexcept = default;

      /// Retrieve all tokens from the specified table in the specified database.
      ///
      /// Parameters:
      ///  - db: pointer to an initialized and connected MYSQL handle (must not be null)
      ///  - database: database/schema name
      ///  - table: table name
      ///
      /// Returns a vector of TokenEntity sorted by id ascending (matching the
      /// SQL ORDER BY id ASC in the original script).
      ///
      /// Throws std::runtime_error on MySQL errors.
      std::vector<TokenEntity> getTokens( MYSQL* db, const std::string& database, const std::string& table ) const;
};
