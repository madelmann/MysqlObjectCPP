#pragma once

// Standard library
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

/// Scanner
///
/// A small file-backed text reader that loads the entire file into memory
/// and exposes the contents as a string and const iterators. Copying is
/// disabled because std::ifstream is non-copyable; move semantics are allowed.
class Scanner
{
   public:

      /// Open and read the file contents.
      ///
      /// Throws std::runtime_error if the file cannot be opened.
      explicit Scanner( const std::string& filename );

      // Non-copyable
      Scanner( const Scanner& )            = delete;
      Scanner& operator=( const Scanner& ) = delete;

      // Movable
      Scanner( Scanner&& ) noexcept            = default;
      Scanner& operator=( Scanner&& ) noexcept = default;

      ~Scanner() = default;

      /// Return the filename that was used to open the file.
      std::string getFilename() const noexcept;

      /// Return const iterators to iterate over the loaded text.
      std::string::const_iterator begin() const noexcept;
      std::string::const_iterator end() const noexcept;

      /// Return the loaded text. Returns a const reference to avoid copying.
      const std::string& getText() const noexcept;

      /// Rewind the underlying file and re-read its contents.
      /// If the file wasn't open, this will attempt to reopen it.
      /// Throws std::runtime_error on I/O errors.
      void reset();

      /// Convenience: whether the underlying file was successfully opened.
      bool isOpen() const noexcept;

   private:

      /// Read the file into mText. Assumes mFile is open.
      /// This function may throw std::runtime_error on I/O errors.
      void readFile();

   private:

      std::ifstream mFile;
      std::string   mFilename;
      std::string   mText;
};
