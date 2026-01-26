
#pragma once

// Library includes
#include <exception>
#include <map>
#include <string>

// Project includes


class DatatypeMapper
{
   public:

      DatatypeMapper();

   public:

      void        addType( std::string left, std::string right );
      std::string lookupType( const std::string& type ) const;

   private:

      void insertPair( const std::string& line );
      void load();

   private:

      std::map<std::string, std::string> mDataTypes;
};
