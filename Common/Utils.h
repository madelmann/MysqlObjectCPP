
#ifndef Json_Utils_h
#define Json_Utils_h


// Library includes
#include <mariadb/mysql.h>
#include <sstream>
#include <string>
#include <vector>

// Project includes

// Forward declarations

// Namespace declarations


namespace Common
{
   namespace Utils
   {


      bool   toBool( const std::string& value );
      double toDouble( const std::string& value );
      float  toFloat( const std::string& value );
      int    toInt( const std::string& value );
      size_t toUInt( const std::string& value );

      template <class T>
      inline std::string toString( const T& t )
      {
         std::stringstream ss;
         ss << t;
         return ss.str();
      }

      std::string prettify( std::string name );

      std::vector<std::string> split( const std::string& str, char delim );


      int findFieldIndexByName( MYSQL_RES* res, const char* name );

   }
}


#endif
