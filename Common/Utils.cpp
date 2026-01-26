
// Header
#include "Utils.h"

// Library includes
#include <algorithm>
#include <iostream>
#include <sstream>

// Project includes

// Namespace declarations


namespace Common
{
   namespace Utils
   {


      bool toBool( const std::string& value )
      {
         std::stringstream ss( value );
         bool              v;
         ss >> v;

         return v;
      }

      double toDouble( const std::string& value )
      {
         std::stringstream ss( value );
         double            v;
         ss >> v;

         return v;
      }

      float toFloat( const std::string& value )
      {
         std::stringstream ss( value );
         float             v;
         ss >> v;

         return v;
      }

      int32_t toInt( const std::string& value )
      {
         std::stringstream ss( value );
         int32_t           v;
         ss >> v;

         return v;
      }

      size_t toUInt( const std::string& value )
      {
         std::stringstream ss( value );
         size_t            v;
         ss >> v;

         return v;
      }

      std::string prettify( std::string s )
      {
         std::string out;
         out.reserve( s.size() );

         bool uppercaseNext = true;
         for( unsigned char ch : s )
         {
            if( ch == '_' )
            {
               uppercaseNext = true;
               continue;
            }

            if( uppercaseNext )
            {
               out.push_back( static_cast<char>( std::toupper( ch ) ) );
               uppercaseNext = false;
            }
            else
            {
               out.push_back( static_cast<char>( ch ) );
            }
         }

         return out;
      }

      std::vector<std::string> split( const std::string& str, char delim )
      {
         std::stringstream        ss( str );
         std::string              segment;
         std::vector<std::string> seglist;

         while( std::getline( ss, segment, delim ) )
         {
            seglist.push_back( segment );
         }

         return seglist;
      }

      int32_t findFieldIndexByName( MYSQL_RES* res, const char* name )
      {
         if( ! res || ! name )
            return -1;
         unsigned int num_fields = mysql_num_fields( res );
         MYSQL_FIELD* fields     = mysql_fetch_fields( res );
         std::string  wanted( name );
         std::transform( wanted.begin(), wanted.end(), wanted.begin(), []( unsigned char c ) { return std::tolower( c ); } );

         for( unsigned int i = 0; i < num_fields; ++i )
         {
            const char* fname = fields[ i ].name ? fields[ i ].name : "";
            std::string lname( fname );
            std::transform( lname.begin(), lname.end(), lname.begin(), []( unsigned char c ) { return std::tolower( c ); } );
            if( lname == wanted )
            {
               return static_cast<int32_t>( i );
            }
         }

         return -1;
      }


   }
}
