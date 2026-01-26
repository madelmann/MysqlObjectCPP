
#include "TemplateLookup.h"

#include <cstddef>
#include <string>

#include "Consts.h"
#include "Scanner.h"

// Move implementation from header to .cpp

void TemplateLookup::skipToQuote( const std::string& text, std::size_t& pos )
{
   const std::size_t n = text.size();
   while( pos < n && text[ pos ] != '\"' )
   {
      ++pos;
   }
   if( pos < n && text[ pos ] == '\"' )
   {
      // advance to the character after the opening quote
      ++pos;
   }
}

std::string TemplateLookup::parseValue( const std::string& text, std::size_t& pos )
{
   std::string       value;
   const std::size_t n = text.size();
   while( pos < n && text[ pos ] != '\"' )
   {
      value.push_back( text[ pos ] );
      ++pos;
   }

   // advance past the closing quote if present
   if( pos < n && text[ pos ] == '\"' )
   {
      ++pos;
   }

   return value;
}

void TemplateLookup::fetchTemplates()
{
   mTemplates.clear();

   // Read entire templates file
   const std::string filename = CONFIG_DIRECTORY + std::string( "Templates.txt" );
   Scanner           scanner( filename );
   const std::string text = scanner.getText();

   std::size_t       pos = 0;
   const std::size_t n   = text.size();

   while( pos < n )
   {
      // find next key
      skipToQuote( text, pos );
      if( pos >= n )
         break;
      std::string key = parseValue( text, pos );

      // find next value
      skipToQuote( text, pos );
      if( pos >= n )
      {
         // no matching value; stop processing
         break;
      }

      std::string value = parseValue( text, pos );

      if( ! key.empty() || ! value.empty() )
      {
         mTemplates.emplace( std::move( key ), std::move( value ) );
      }
   }
}

const std::map<std::string, std::string>& TemplateLookup::getTemplates() const noexcept
{
   return mTemplates;
}

std::map<std::string, std::string>::const_iterator TemplateLookup::begin() const noexcept
{
   return mTemplates.cbegin();
}

std::map<std::string, std::string>::const_iterator TemplateLookup::end() const noexcept
{
   return mTemplates.cend();
}
