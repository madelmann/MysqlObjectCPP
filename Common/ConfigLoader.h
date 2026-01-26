#pragma once

#include <sstream>
#include <string>

/**
 * Config
 *
 * Configuration holder implemented as a class with static members so it
 * closely matches the original Slang `Config` object while being accessible
 * from C++ translation units.
 */
class Config
{
   public:

      // Database connection / output settings
      static std::string Database;
      static std::string Host; // default: "127.0.0.1"
      static std::string Output;
      static std::string Password;
      static int32_t     Port; // default: 3306
      static std::string User;

      // Return a human-readable representation of the current configuration.
      static std::string toString()
      {
         std::ostringstream ss;
         ss << "Database: '" << Config::Database << "', Host: '" << Config::Host << "', Output: '" << Config::Output << "', User: '"
            << Config::User << "'";
         return ss.str();
      }

   private:

      // Prevent instantiation — this class is only a static holder.
      Config()                           = delete;
      ~Config()                          = delete;
      Config( const Config& )            = delete;
      Config& operator=( const Config& ) = delete;
};

/**
 * ConfigLoader
 *
 * Loads and stores configuration values from/to a JSON file. The implementation
 * file includes the JSON library (JsonCpp) and performs parsing/serialization.
 */
class ConfigLoader
{
   public:

      explicit ConfigLoader( std::string filename );
      ~ConfigLoader() = default;

      // Load configuration from file. Returns true if the file existed and was loaded.
      // May throw std::runtime_error on parse errors or I/O failures.
      bool load();

      // Store current configuration to file. May throw on I/O errors.
      void store() const;

   private:

      std::string mFilename;
};
