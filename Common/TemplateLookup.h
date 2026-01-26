#pragma once

// Standard library
#include <cstddef>
#include <map>
#include <string>

// TemplateLookup
//
// Declaration-only header. Implementation is provided in a separate .cpp
// file. This header intentionally avoids pulling in Scanner/Consts headers
// to minimize inter-file coupling; the implementation file should include
// those project headers.
class TemplateLookup
{
   public:

      TemplateLookup()  = default;
      ~TemplateLookup() = default;

      // Non-copyable
      TemplateLookup( const TemplateLookup& )            = delete;
      TemplateLookup& operator=( const TemplateLookup& ) = delete;

      // Movable
      TemplateLookup( TemplateLookup&& ) noexcept            = default;
      TemplateLookup& operator=( TemplateLookup&& ) noexcept = default;

      /// Load templates from CONFIG_DIRECTORY + "Templates.txt".
      /// Existing templates are cleared first. The implementation may throw on I/O errors.
      void fetchTemplates();

      /// Access the template map.
      const std::map<std::string, std::string>& getTemplates() const noexcept;

      /// Iteration helpers to allow range-for over TemplateLookup.
      std::map<std::string, std::string>::const_iterator begin() const noexcept;
      std::map<std::string, std::string>::const_iterator end() const noexcept;

   private:

      // Utility helpers used by the implementation (defined in .cpp)
      static void        skipToQuote( const std::string& text, std::size_t& pos );
      static std::string parseValue( const std::string& text, std::size_t& pos );

   private:

      std::map<std::string, std::string> mTemplates;
};