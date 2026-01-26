#include "Scanner.h"

#include <iterator>
#include <stdexcept>

// Constructor: open the file and read its contents.
// Throws std::runtime_error if the file cannot be opened.
Scanner::Scanner( const std::string& filename )
   : mFile( filename, std::ios::in | std::ios::binary )
   , mFilename( filename )
{
   if( ! mFile.is_open() )
   {
      throw std::runtime_error( "Scanner: failed to open file: " + filename );
   }

   readFile();
}

std::string Scanner::getFilename() const noexcept
{
   return mFilename;
}

std::string::const_iterator Scanner::begin() const noexcept
{
   return mText.cbegin();
}

std::string::const_iterator Scanner::end() const noexcept
{
   return mText.cend();
}

const std::string& Scanner::getText() const noexcept
{
   return mText;
}

bool Scanner::isOpen() const noexcept
{
   return mFile.is_open();
}

void Scanner::reset()
{
   // If the stream is not open, try to (re)open it.
   if( ! mFile.is_open() )
   {
      mFile.clear();
      mFile.open( mFilename, std::ios::in | std::ios::binary );
      if( ! mFile.is_open() )
      {
         throw std::runtime_error( "Scanner::reset: failed to open file: " + mFilename );
      }
   }

   // Re-read the file from the beginning.
   readFile();
}

void Scanner::readFile()
{
   if( ! mFile.is_open() )
   {
      throw std::runtime_error( "Scanner::readFile: file is not open" );
   }

   // Clear any stream error flags and seek to the beginning.
   mFile.clear();
   mFile.seekg( 0, std::ios::beg );

   // Read entire file into mText using stream iterators.
   mText.assign( std::istreambuf_iterator<char>( mFile ), std::istreambuf_iterator<char>() );

   // If a non-EOF error occurred, report it.
   if( mFile.fail() && ! mFile.eof() )
   {
      throw std::runtime_error( "Scanner::readFile: I/O error while reading file: " + mFilename );
   }
}