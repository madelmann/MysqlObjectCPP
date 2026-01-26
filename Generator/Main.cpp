
// Standard
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

// Project (Common)
#include "../Common/ConfigLoader.h"
#include "../Common/Consts.h"

// Local generator
#include "CodeGenerator.h"


// Print usage text similar to the original Slang script
static void printUsage()
{
   std::cout << "Usage: program [options]" << std::endl;
   std::cout << std::endl;
   std::cout << "  --database <schema>    sets the database schema to connect to" << std::endl;
   std::cout << "  --host <host>          sets the host to connect to" << std::endl;
   std::cout << "  --output <folder>      sets the output folder for the generated files (default: current directory)" << std::endl;
   std::cout << "  --password <pw>        sets the password used to connect to the database" << std::endl;
   std::cout << "  --port <number>        sets the port used to connect to the database" << std::endl;
   std::cout << "  --user <user>          sets the user used to connect to the database" << std::endl;
   std::cout << "  --version              print program version" << std::endl;
   std::cout << "  --help                 print this usage text" << std::endl;
   std::cout << std::endl;
}

// Print version text similar to original
static void printVersion()
{
   std::cout << APP_NAME << " " << APP_VERSION << " " << APP_COPYRIGHT << std::endl;
   std::cout << std::endl;
}

// Minimal command-line parser:
// - options are long form: --database, --host, --output, --password, --port, --user, --version, --help
// - a single optional positional argument is accepted as the config directory (cfg); defaults to "."
static std::map<std::string, std::string> parseArguments( int argc, char** argv, std::string& outConfigDir, bool& outPrintHelp,
                                                          bool& outPrintVersion )
{
   std::map<std::string, std::string> opts;
   outPrintHelp    = false;
   outPrintVersion = false;
   outConfigDir    = ".";

   for( int i = 1; i < argc; ++i )
   {
      std::string a( argv[ i ] );

      if( a.size() >= 2 && a[ 0 ] == '-' && a[ 1 ] == '-' )
      {
         std::string key = a.substr( 2 );

         if( key == "help" )
         {
            outPrintHelp = true;
         }
         else if( key == "version" )
         {
            outPrintVersion = true;
         }
         else if( key == "database" || key == "host" || key == "output" || key == "password" || key == "port" || key == "user" )
         {
            // take next token as value
            if( i + 1 < argc )
            {
               std::string val( argv[ ++i ] );
               opts[ key ] = val;
            }
            else
            {
               std::cerr << "Missing value for option --" << key << std::endl;
            }
         }
         else
         {
            // unknown option
            std::cerr << "Unknown option: " << a << std::endl;
         }
      }
      else
      {
         // positional - treat first positional as config directory
         if( outConfigDir == "." )
         {
            outConfigDir = a;
         }
      }
   }

   return opts;
}

// Entry point for the generator workflow
int main( int argc, char** argv )
{
   // Parse args
   std::string cfgDir;
   bool        wantHelp    = false;
   bool        wantVersion = false;
   auto        opts        = parseArguments( argc, argv, cfgDir, wantHelp, wantVersion );

   if( wantHelp )
   {
      printUsage();
      return 0;
   }

   if( wantVersion )
   {
      printVersion();
      return 0;
   }

   try
   {
      // Load config from cfgDir/generate.json if present
      std::string cfgPath = cfgDir;
      if( ! cfgPath.empty() && cfgPath.back() == '/' )
      {
         cfgPath.pop_back();
      }
      std::string cfgFile = cfgPath + "/generate.json";

      ConfigLoader loader( cfgFile );
      // loader.load() returns false if file not present, no error
      loader.load();

      // Apply CLI overrides
      if( opts.count( "database" ) )
         Config::Database = opts[ "database" ];
      if( opts.count( "host" ) )
         Config::Host = opts[ "host" ];
      if( opts.count( "output" ) )
         Config::Output = opts[ "output" ];
      if( opts.count( "password" ) )
         Config::Password = opts[ "password" ];
      if( opts.count( "user" ) )
         Config::User = opts[ "user" ];
      if( opts.count( "port" ) )
      {
         try
         {
            Config::Port = std::stoi( opts[ "port" ] );
         }
         catch( ... )
         {
            std::cerr << "Warning: invalid port value '" << opts[ "port" ] << "', using default " << Config::Port << std::endl;
         }
      }

      if( Config::Database.empty() )
      {
         std::cerr << "database missing!" << std::endl;
         return -1;
      }

      // Run code generator
      CodeGenerator generator;
      generator.process();

      // Save config (overwrites the same file)
      loader.store();

      return 0;
   }
   catch( const std::exception& e )
   {
      std::cerr << "Exception: " << e.what() << std::endl;
      return -1;
   }
   catch( ... )
   {
      std::cerr << "Exception: caught unknown exception" << std::endl;
      return -1;
   }
}
