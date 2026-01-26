
#include "DatatypeMapper.h"

// Library includes

// Project includes
#include "Consts.h"
#include "Scanner.h"
#include "Utils.h"


DatatypeMapper::DatatypeMapper()
{
   load();
}

void DatatypeMapper::addType( std::string left, std::string right )
{
   mDataTypes.insert( std::make_pair( left, right ) );
}

std::string DatatypeMapper::lookupType( const std::string& type ) const
{
   for( auto p : mDataTypes )
   {
      if( p.first == type )
      {
         return p.second;
      }
   }

   // throw std::exception( "Type '" + type + "' not found!" );
   return std::string();
}

void DatatypeMapper::insertPair( const std::string& line )
{
   auto pair = Common::Utils::split( line, ':' );
   if( pair.size() != 2 )
   {
      return;
   }

   mDataTypes.insert( std::make_pair( pair.front(), pair.back() ) );
}

void DatatypeMapper::load()
{
   auto data = Scanner( CONFIG_DIRECTORY + "DataTypes.txt" ).getText();

   std::string c;
   std::string text;

   auto charIt = data.begin();

   while( charIt != data.end() )
   {
      c = ( *++charIt );

      if( c == " " || c == "	" )
      {
         continue;
      }
      else if( c == LINEBREAK )
      {
         insertPair( text );

         text = "";
         continue;
      }

      text += c;
   }
}
