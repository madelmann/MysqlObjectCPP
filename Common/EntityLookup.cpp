
#include "EntityLookup.h"

#include <mariadb/mysql.h>

#include "../_config_/Config.h"


EntityLookup::EntityLookup( MYSQL* databaseHandle, std::string databaseName )
{
   mDatabaseHandle = databaseHandle;
   mDatabaseName   = std::move( databaseName );
}

void EntityLookup::fetchEntities()
{
   mFunctions  = fetchFunctions();
   mProcedures = fetchProcedures();
   mTables     = getEntitiesByType( "BASE TABLE" );
   mViews      = getEntitiesByType( "VIEW" );
}

EntityType EntityLookup::getEntity( std::string entityName ) const
{
   auto tableIt = mTables.find( entityName );
   if( tableIt != mTables.end() )
   {
      return tableIt->second;
   }

   auto viewIt = mViews.find( entityName );
   if( viewIt != mViews.end() )
   {
      return viewIt->second;
   }

   return EntityType();
}

std::map<std::string, EntityType> EntityLookup::getEntitiesByType( std::string entityType ) const
{
   auto query = "SHOW FULL TABLES IN " + mDatabaseName + " WHERE TABLE_TYPE LIKE '" + entityType + "'";

   auto error = mysql_query( mDatabaseHandle, query.c_str() );
   if( error )
   {
      throw mysql_error( mDatabaseHandle );
   }

   std::map<std::string, EntityType> entities;

   auto result = mysql_store_result( mDatabaseHandle );
   while( mysql_fetch_row( result ) )
   {
      auto name = std::string( result->current_row[ 0 ] );

      auto fields = mFieldLookup.getFields( mDatabaseHandle, name );

      bool hasId    = false;
      bool hasToken = false;
      for( FieldEntry field : fields )
      {
         if( field.RealName == PrimaryKeyName )
         {
            hasId = true;
         }
         else if( field.RealName == TokenKeyName )
         {
            hasToken = true;
         }
      }

      std::vector<TokenEntity> tokens;
      if( hasId && hasToken )
      {
         tokens = mTokenLookup.getTokens( mDatabaseHandle, mDatabaseName, name );
      }

      entities.insert( std::make_pair( name, EntityType( name, entityType, ( hasId && hasToken ), fields, tokens ) ) );
   }

   return entities;
}

std::map<std::string, EntityType> EntityLookup::fetchFunctions() const
{
   auto query = "SHOW FUNCTION STATUS WHERE DB = '" + mDatabaseName + "'";

   auto error = mysql_query( mDatabaseHandle, query.c_str() );
   if( error )
   {
      throw mysql_error( mDatabaseHandle );
   }

   std::map<std::string, EntityType> entities;

   auto result = mysql_store_result( mDatabaseHandle );
   while( mysql_fetch_row( result ) )
   {
      auto entityName = std::string( result->current_row[ 1 ] );

      auto fields = mFieldLookup.getParameters( mDatabaseHandle, entityName );

      entities.insert( std::make_pair( entityName, EntityType( entityName, "FUNCTION", false, fields, std::vector<TokenEntity>() ) ) );
   }

   return entities;
}

std::map<std::string, EntityType> EntityLookup::fetchProcedures() const
{
   auto query = "SHOW PROCEDURE STATUS WHERE DB = '" + mDatabaseName + "'";

   auto error = mysql_query( mDatabaseHandle, query.c_str() );
   if( error )
   {
      throw mysql_error( mDatabaseHandle );
   }

   std::map<std::string, EntityType> entities;

   auto result = mysql_store_result( mDatabaseHandle );
   while( mysql_fetch_row( result ) )
   {
      auto entityName = std::string( result->current_row[ 1 ] );

      auto fields = mFieldLookup.getParameters( mDatabaseHandle, entityName );

      entities.insert( std::make_pair( entityName, EntityType( entityName, "PROCEDURE", false, fields, std::vector<TokenEntity>() ) ) );
   }

   return entities;
}
