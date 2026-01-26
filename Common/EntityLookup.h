#pragma once

#include <map>
#include <mariadb/mysql.h>
#include <string>
#include <vector>

// Project imports
#include "Consts.h"
#include "DatatypeMapper.h"
#include "FieldLookup.h"
#include "TokenLookup.h"


class EntityType
{
   public:

      std::vector<FieldEntry>  Fields;
      bool                     HasLookup;
      std::string              Name;
      std::vector<TokenEntity> Tokens;
      std::string              Type;

      EntityType() = default;

      EntityType( std::string name, std::string type, bool hasLookup, std::vector<FieldEntry> fields, std::vector<TokenEntity> tokens )
      {
         Fields    = fields;
         HasLookup = hasLookup;
         Name      = name;
         Tokens    = tokens;
         Type      = type;
      }

      std::string toString() const
      {
         return Name;
      }
};

class EntityLookup
{
   public:

      EntityLookup( MYSQL* databaseHandle, std::string databaseName );

      void       fetchEntities();
      EntityType getEntity( std::string entityName ) const;

      std::map<std::string, EntityType> getFunctions() const
      {
         return mFunctions;
      }

      std::map<std::string, EntityType> getProcedures() const
      {
         return mProcedures;
      }

      std::map<std::string, EntityType> getTables() const
      {
         return mTables;
      }

      std::map<std::string, EntityType> getViews() const
      {
         return mViews;
      }

   private:

      std::map<std::string, EntityType> fetchFunctions() const;
      std::map<std::string, EntityType> fetchProcedures() const;
      std::map<std::string, EntityType> getEntitiesByType( std::string entityType ) const;

   private:

      MYSQL*                            mDatabaseHandle;
      std::string                       mDatabaseName;
      FieldLookup                       mFieldLookup;
      std::map<std::string, EntityType> mFunctions;
      std::map<std::string, EntityType> mProcedures;
      std::map<std::string, EntityType> mTables;
      TokenLookup                       mTokenLookup;
      std::map<std::string, EntityType> mViews;
};
