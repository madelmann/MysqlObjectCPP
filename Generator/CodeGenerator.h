#pragma once

// Standard library
#include <map>
#include <mariadb/mysql.h>
#include <string>
#include <vector>

// Project includes (Common) - use relative paths to the Common directory
#include "../Common/ConfigLoader.h"
#include "../Common/Consts.h"
#include "../Common/EntityLookup.h"
#include "../Common/Scanner.h"
#include "../Common/TemplateLookup.h"
#include "../Common/Utils.h"

/// CodeGenerator
///
/// Translated from the Slang `CodeGenerator.os`. This header provides the
/// class interface only. Implementation will be provided in the corresponding
/// .cpp file. The class coordinates reading DB metadata and generating code
/// files (functions, procedures, tables, views, lookups) using templates.
class CodeGenerator
{
   public:

      CodeGenerator()  = default;
      ~CodeGenerator() = default;

      // Non-copyable to avoid accidental copies of heavy members
      CodeGenerator( const CodeGenerator& )            = delete;
      CodeGenerator& operator=( const CodeGenerator& ) = delete;

      // Main entry point: connect, generate artifacts, disconnect.
      // Throws std::runtime_error on fatal errors (DB/connect/IO).
      void process();

   private:

      // Database lifecycle
      void connect();
      void disconnect();

      // Generation steps
      void generateDriver();
      void generateFunctions();
      void generateProcedures();
      void generateTables();
      void generateViews();
      void generateLookups();

      // Helpers that produce pieces of generated code from metadata
      std::string generateLoaders( const std::string& entityName, const std::vector<FieldEntry>& fields, bool usePrimaryKey = true ) const;
      std::string generateEnumDeclarations( const EntityType& entity ) const;
      std::string generateEnumFromToken( const std::string& type, const EntityType& entity ) const;
      std::string generateEnumMembers( const EntityType& entity ) const;
      std::string generateEnumToToken( const std::string& type, const EntityType& entity ) const;

      std::string generateMemberDecl( const std::string& entityName, const std::vector<FieldEntry>& fields ) const;
      std::string generateMemberList( const std::string& entityName, const std::vector<FieldEntry>& fields,
                                      bool usePrimaryKey = true ) const;
      std::string generateMemberPairs( const std::string& entityName, const std::vector<FieldEntry>& fields,
                                       bool usePrimaryKey = true ) const;
      std::string generateMemberValues( const std::string& entityName, const std::vector<FieldEntry>& fields,
                                        bool usePrimaryKey = true ) const;

      std::string generateParameterDeclaration( const std::string& entityName, const std::vector<FieldEntry>& fields,
                                                bool skipFirst = false ) const;
      std::string generateParameterUsage( const std::string& entityName, const std::vector<FieldEntry>& fields,
                                          bool skipFirst = false ) const;

      std::string generateReturnType( const std::vector<FieldEntry>& fields ) const;

      std::string generateUpdates( const std::string& entityName, const std::vector<FieldEntry>& fields, bool usePrimaryKey = true ) const;

      // Template replacement utilities
      void prepareFolders();
      void replaceSpecialTemplates( std::string& templ, const EntityType& entity );
      void replaceUserTemplates( std::string& templ ) const;

   private:

      // Underlying MySQL handle (raw pointer from client library)
      MYSQL* mDatabaseHandle = nullptr;

      // Lookup helpers
      EntityLookup   mEntityLookup{ nullptr, "" }; // initialized later in process()
      TemplateLookup mTemplateLookup;
};
