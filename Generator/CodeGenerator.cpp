/*
 * src/Generator/CodeGenerator.cpp
 *
 * First-pass translation of Generator/CodeGenerator.os to C++.
 *
 * This implementation focuses on the main control flow and the template
 * generation helpers. It aims to mirror the original Slang logic but keeps
 * error handling and some behaviors idiomatic to C++.
 */

#include "CodeGenerator.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>

#include "../_config_/Config.h"


// Helper: replace all occurrences of 'from' with 'to' in s.
static void replaceAll( std::string& s, const std::string& from, const std::string& to )
{
   if( from.empty() )
      return;

   size_t pos = 0;
   while( ( pos = s.find( from, pos ) ) != std::string::npos )
   {
      s.replace( pos, from.length(), to );
      pos += to.length();
   }
}

// Helper: write text to file, throws on failure
static void writeFile( const std::string& filename, const std::string& text )
{
   std::ofstream ofs( filename, std::ofstream::out | std::ofstream::trunc );
   if( ! ofs.is_open() )
   {
      throw std::runtime_error( "Failed to open file for writing: " + filename );
   }
   ofs << text;
   ofs.close();
}

void CodeGenerator::process()
{
   // connect to database
   connect();

   // initialize lookups
   mEntityLookup = EntityLookup( mDatabaseHandle, Config::Database );
   mEntityLookup.fetchEntities();

   mTemplateLookup.fetchTemplates();

   // prepare output folders for lookups, tables and views
   prepareFolders();

   // generate files
   generateDriver();
   generateFunctions();
   generateProcedures();
   generateTables();
   generateViews();
   generateLookups();

   // disconnect
   disconnect();
}

void CodeGenerator::connect()
{
   mDatabaseHandle = mysql_init( nullptr );
   if( ! mDatabaseHandle )
   {
      throw std::runtime_error( "mysql_init failed" );
   }

   mDatabaseHandle = mysql_real_connect( mDatabaseHandle, Config::Host.c_str(), Config::User.c_str(), Config::Password.c_str(),
                                         Config::Database.c_str(), Config::Port, nullptr, 0 );

   if( ! mDatabaseHandle )
   {
      throw std::runtime_error( std::string( "failed to connect to database '" ) + Config::Database + "'" );
   }
}

void CodeGenerator::disconnect()
{
   if( mDatabaseHandle )
   {
      mysql_close( mDatabaseHandle );
      mDatabaseHandle = nullptr;
   }
}

void CodeGenerator::generateDriver()
{
   std::string keyLookupTemplate = Scanner( CONFIG_DIRECTORY + "Driver.txt" ).getText();

   writeFile( Config::Output + "/Driver.hpp", keyLookupTemplate );
}

void CodeGenerator::generateFunctions()
{
   auto entities = mEntityLookup.getFunctions();
   if( entities.empty() )
   {
      return;
   }

   // function template
   std::string baseTemplate = Scanner( CONFIG_DIRECTORY + "Function.txt" ).getText();

   std::string libraryImports = LINEBREAK;
   libraryImports += "// import all library files";
   libraryImports += LINEBREAK;

   int count = 0;
   for( const auto& pair : entities )
   {
      const EntityType& entity = pair.second;

      std::string templ = baseTemplate;

      replaceAll( templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify( entity.Name ) );
      replaceAll( templ, TEMPLATE_PARAMETER_DECLARATION, generateParameterDeclaration( entity.Name, entity.Fields, true ) );
      replaceAll( templ, TEMPLATE_PARAMETER_USAGE, generateParameterUsage( entity.Name, entity.Fields, true ) );
      replaceAll( templ, TEMPLATE_RETURN_TYPE, generateReturnType( entity.Fields ) );

      std::string outPath = Config::Output + "/Functions/" + Common::Utils::prettify( entity.Name ) + ".hpp";
      writeFile( outPath, templ );

      libraryImports += "#include \"" + Common::Utils::prettify( entity.Name ) + ".hpp\"" + LINEBREAK;

      ++count;
   }

   libraryImports += LINEBREAK;
   writeFile( Config::Output + "/Functions/All.hpp", libraryImports );

   std::cout << count << " function objects generated." << std::endl;
}

void CodeGenerator::generateProcedures()
{
   auto entities = mEntityLookup.getProcedures();
   if( entities.empty() )
   {
      return;
   }

   std::string baseTemplate = Scanner( CONFIG_DIRECTORY + "Procedure.txt" ).getText();

   std::string libraryImports = LINEBREAK;
   libraryImports += "// import all library files";
   libraryImports += LINEBREAK;

   int count = 0;
   for( const auto& pair : entities )
   {
      const EntityType& entity = pair.second;

      std::string templ = baseTemplate;

      replaceAll( templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify( entity.Name ) );
      replaceAll( templ, TEMPLATE_PARAMETER_DECLARATION, generateParameterDeclaration( entity.Name, entity.Fields ) );
      replaceAll( templ, TEMPLATE_PARAMETER_USAGE, generateParameterUsage( entity.Name, entity.Fields ) );

      std::string outPath = Config::Output + "/Procedures/" + Common::Utils::prettify( entity.Name ) + ".hpp";
      writeFile( outPath, templ );

      libraryImports += "#include \"" + Common::Utils::prettify( entity.Name ) + ".hpp\"" + LINEBREAK;

      ++count;
   }

   libraryImports += LINEBREAK;
   writeFile( Config::Output + "/Procedures/All.hpp", libraryImports );

   std::cout << count << " procedure objects generated." << std::endl;
}

std::string CodeGenerator::generateLoaders( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                            bool usePrimaryKey ) const
{
   std::string result;

   for( const auto& field : fields )
   {
      if( ! usePrimaryKey && field.RealName == PrimaryKeyName )
         continue;

      if( ! result.empty() )
         result += LINEBREAK;

      if( field.PrettyType == "string" )
         result += MEMBER_LOAD_PREFIX + field.PrettyName + " = Driver::mysql_get_field_value( result, row, \"" + field.RealName + "\" );";
      else if( field.PrettyType == "double" )
         result += MEMBER_LOAD_PREFIX + field.PrettyName + " = atol( Driver::mysql_get_field_value( result, row, \"" + field.RealName
                   + "\" ) );";
      else if( field.PrettyType == "float" )
         result += MEMBER_LOAD_PREFIX + field.PrettyName + " = atof( Driver::mysql_get_field_value( result, row, \"" + field.RealName
                   + "\" ) );";
      else if( field.PrettyType == "int32_t" )
         result += MEMBER_LOAD_PREFIX + field.PrettyName + " = atoi( Driver::mysql_get_field_value( result, row, \"" + field.RealName
                   + "\" ) );";
   }

   return result;
}

void CodeGenerator::generateLookups()
{
   auto entities = mEntityLookup.getTables();
   if( entities.empty() )
      return;

   std::string baseTemplate = Scanner( CONFIG_DIRECTORY + "Lookup.txt" ).getText();

   std::string libraryImports = LINEBREAK;
   libraryImports += "// import all library files";
   libraryImports += LINEBREAK;

   int count = 0;
   for( const auto& kv : entities )
   {
      const std::string& name   = kv.first;
      const EntityType&  entity = kv.second;

      if( ! entity.HasLookup )
         continue;

      std::string templ = baseTemplate;
      replaceAll( templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify( name ) );
      replaceAll( templ, TEMPLATE_ENUM_DECLARATION, generateEnumDeclarations( entity ) );
      replaceAll( templ, TEMPLATE_ENUM_MEMBERS, generateEnumMembers( entity ) );
      replaceAll( templ, TEMPLATE_ENUM_FROM_TOKEN, generateEnumFromToken( Common::Utils::prettify( name ), entity ) );
      replaceAll( templ, TEMPLATE_ENUM_TO_TOKEN, generateEnumToToken( Common::Utils::prettify( name ), entity ) );

      std::string outPath = Config::Output + "/Lookups/" + Common::Utils::prettify( name ) + ".hpp";
      writeFile( outPath, templ );

      libraryImports += "#include \"" + Common::Utils::prettify( name ) + ".hpp\"" + LINEBREAK;

      ++count;
   }

   libraryImports += LINEBREAK;
   writeFile( Config::Output + "/Lookups/All.hpp", libraryImports );

   std::cout << count << " lookup objects generated." << std::endl;

   if( count > 0 )
   {
      std::string keyLookupTemplate = Scanner( CONFIG_DIRECTORY + "KeyLookup.txt" ).getText();
      // replace user templates in keyLookupTemplate
      // copy of replaceUserTemplates but local
      auto userTemplates = mTemplateLookup.getTemplates();
      for( const auto& p : userTemplates )
      {
         replaceAll( keyLookupTemplate, p.first, p.second );
      }

      writeFile( Config::Output + "/KeyLookup.hpp", keyLookupTemplate );
   }
}

std::string CodeGenerator::generateEnumDeclarations( const EntityType& entity ) const
{
   std::string result;
   const auto& tokens = entity.Tokens;
   for( size_t i = 0; i < tokens.size(); ++i )
   {
      const auto& t = tokens[ i ];
      if( ! result.empty() )
      {
         if( i < tokens.size() )
            result += ",";
         result += LINEBREAK;
      }
      result += "    " + t.Token + " = " + std::to_string( t.Id );
   }
   return result;
}

std::string CodeGenerator::generateEnumFromToken( const std::string& type, const EntityType& entity ) const
{
   std::string result;
   for( const auto& t : entity.Tokens )
   {
      if( ! result.empty() )
         result += LINEBREAK;
      result += "        if ( token == \"" + t.Token + "\" ) return " + type + "::" + t.Token + ";";
   }
   return result;
}

std::string CodeGenerator::generateEnumMembers( const EntityType& entity ) const
{
   std::string result;
   for( size_t i = 0; i < entity.Tokens.size(); ++i )
   {
      const auto& t = entity.Tokens[ i ];
      if( ! result.empty() )
      {
         if( i < entity.Tokens.size() )
            result += ";";
         result += LINEBREAK;
      }
      result += "    static constexpr int32_t " + t.Token + " = " + std::to_string( t.Id );
   }
   return result + ";";
}

std::string CodeGenerator::generateEnumToToken( const std::string& type, const EntityType& entity ) const
{
   std::string result;
   for( const auto& t : entity.Tokens )
   {
      if( ! result.empty() )
         result += LINEBREAK;
      result += "        if ( id == " + type + "::" + t.Token + " ) return \"" + t.Token + "\";";
   }
   return result;
}

std::string CodeGenerator::generateMemberDecl( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( ! result.empty() )
         result += LINEBREAK;
      result += MEMBER_DECLARATION_PREFIX + field.PrettyType + " " + field.PrettyName + ";";
   }
   return result;
}

std::string CodeGenerator::generateMemberList( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                               bool usePrimaryKey ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( ! usePrimaryKey && field.RealName == PrimaryKeyName )
         continue;
      if( ! result.empty() )
         result += ", ";
      result += "`" + field.RealName + "`";
   }
   return result;
}

std::string CodeGenerator::generateMemberPairs( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                                bool usePrimaryKey ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( ! usePrimaryKey && field.RealName == PrimaryKeyName )
         continue;
      if( ! result.empty() )
         result += ", ";
      if( field.RealType == "datetime" || field.RealType == "timestamp" )
      {
         result += "`" + field.RealName + "` = NULLIF('\" << " + field.PrettyName + " << \"', '')";
      }
      else
      {
         result += "`" + field.RealName + "` = '\" << " + field.PrettyName + " << \"'";
      }
   }
   return result;
}

std::string CodeGenerator::generateMemberValues( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                                 bool usePrimaryKey ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( ! usePrimaryKey && field.RealName == PrimaryKeyName )
         continue;
      if( ! result.empty() )
         result += ", ";
      if( field.RealType == "datetime" || field.RealType == "timestamp" )
      {
         result += "NULLIF('\" << " + field.PrettyName + " << \"', '')";
      }
      else
      {
         result += "'\" << " + field.PrettyName + " << \"'";
      }
   }
   return result;
}

std::string CodeGenerator::generateParameterDeclaration( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                                         bool /*skipFirst*/ ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( field.PrettyName.empty() )
         continue; // return type in Slang had no PrettyName
      if( ! result.empty() )
         result += " ";
      result += field.PrettyType + " " + field.PrettyName + ",";
   }
   return result;
}

std::string CodeGenerator::generateParameterUsage( const std::string& /*entityName*/, const std::vector<FieldEntry>& fields,
                                                   bool /*skipFirst*/ ) const
{
   std::string result;
   for( const auto& field : fields )
   {
      if( field.PrettyName.empty() )
         continue;
      if( ! result.empty() )
         result += ", ";
      if( field.RealType == "datetime" || field.RealType == "timestamp" )
      {
         result += "NULLIF('\" + " + field.PrettyName + " + \"', '')";
      }
      else
      {
         result += "'\" + " + field.PrettyName + " + \"'";
      }
   }
   return result;
}

std::string CodeGenerator::generateReturnType( const std::vector<FieldEntry>& fields ) const
{
   for( const auto& field : fields )
   {
      // the Slang code used the first field as the return type for functions
      return field.PrettyType;
   }
   throw std::runtime_error( "invalid return type" );
}

void CodeGenerator::generateTables()
{
   auto entities = mEntityLookup.getTables();
   if( entities.empty() )
      return;

   std::string baseTemplateWithId    = Scanner( CONFIG_DIRECTORY + "table_with_id.txt" ).getText();
   std::string baseTemplateWithoutId = Scanner( CONFIG_DIRECTORY + "table_without_id.txt" ).getText();

   std::string libraryImports = LINEBREAK;
   libraryImports += "// import all library files";
   libraryImports += LINEBREAK;

   FieldEntry idField( PrimaryKeyName, "Id", "int", "int" );

   int count = 0;
   for( const auto& kv : entities )
   {
      const std::string& name   = kv.first;
      const EntityType&  entity = kv.second;

      std::string templ;
      // find if idField exists in entity.Fields by RealName
      bool hasId = false;
      for( const auto& f : entity.Fields )
      {
         if( f.RealName == PrimaryKeyName )
         {
            hasId = true;
            break;
         }
      }

      if( hasId )
         templ = baseTemplateWithId;
      else
         templ = baseTemplateWithoutId;

      // replace special and user templates
      replaceSpecialTemplates( templ, entity );
      replaceUserTemplates( templ );

      std::string outPath = Config::Output + "/Tables/" + Common::Utils::prettify( name ) + ".hpp";
      writeFile( outPath, templ );

      libraryImports += "#include \"" + Common::Utils::prettify( name ) + ".hpp\"" + LINEBREAK;

      ++count;
   }

   libraryImports += LINEBREAK;
   writeFile( Config::Output + "/Tables/All.hpp", libraryImports );

   std::cout << count << " table objects generated." << std::endl;
}

std::string CodeGenerator::generateUpdates( const std::string& /*entityName*/, const std::vector<FieldEntry>& /*fields*/,
                                            bool /*usePrimaryKey*/ ) const
{
   return MEMBER_LOAD_PREFIX + "// UPDATE: not yet implemented";
}

void CodeGenerator::generateViews()
{
   auto entities = mEntityLookup.getViews();
   if( entities.empty() )
      return;

   std::string baseTemplateWithId    = Scanner( CONFIG_DIRECTORY + "view_with_id.txt" ).getText();
   std::string baseTemplateWithoutId = Scanner( CONFIG_DIRECTORY + "view_without_id.txt" ).getText();

   std::string libraryImports = LINEBREAK;
   libraryImports += "// import all library files";
   libraryImports += LINEBREAK;

   FieldEntry idField( PrimaryKeyName, "Id", "int", "int" );

   int count = 0;
   for( const auto& kv : entities )
   {
      const std::string& name   = kv.first;
      const EntityType&  entity = kv.second;

      std::string templ;
      bool        hasId = false;
      for( const auto& f : entity.Fields )
      {
         if( f.RealName == PrimaryKeyName )
         {
            hasId = true;
            break;
         }
      }

      templ = hasId ? baseTemplateWithId : baseTemplateWithoutId;

      replaceSpecialTemplates( templ, entity );
      replaceUserTemplates( templ );

      std::string outPath = Config::Output + "/Views/" + Common::Utils::prettify( name ) + ".hpp";
      writeFile( outPath, templ );

      libraryImports += "#include \"" + Common::Utils::prettify( name ) + ".hpp\"" + LINEBREAK;

      ++count;
   }

   libraryImports += LINEBREAK;
   writeFile( Config::Output + "/Views/All.hpp", libraryImports );

   std::cout << count << " view objects generated." << std::endl;
}

void CodeGenerator::prepareFolders()
{
   int32_t result{ 0 };

   // create required folders using mkdir -p for portability
   std::string cmd;
   cmd    = "mkdir -p " + ::Config::Output + "/Lookups";
   result = std::system( cmd.c_str() );
   cmd    = "mkdir -p " + ::Config::Output + "/Tables";
   result = std::system( cmd.c_str() );
   cmd    = "mkdir -p " + ::Config::Output + "/Views";
   result = std::system( cmd.c_str() );
   cmd    = "mkdir -p " + ::Config::Output + "/Functions";
   result = std::system( cmd.c_str() );
   cmd    = "mkdir -p " + ::Config::Output + "/Procedures";
   result = std::system( cmd.c_str() );

   if( result != 0 )
   {
      std::cout << "Result: " << result << std::endl;
   }
}

void CodeGenerator::replaceSpecialTemplates( std::string& templ, const EntityType& entity )
{
   const auto& fields = entity.Fields;

   std::string primaryKeyType;
   for( const auto& field : fields )
   {
      if( field.RealName == PrimaryKeyName )
      {
         primaryKeyType = field.PrettyType;
         break;
      }
   }

   replaceAll( templ, TEMPLATE_ENTITY_NAME, entity.Name );
   replaceAll( templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify( entity.Name ) );
   // uppercase helper
   std::string upper = entity.Name;
   std::transform( upper.begin(), upper.end(), upper.begin(), []( unsigned char c ) { return std::toupper( c ); } );
   replaceAll( templ, TEMPLATE_ENTITY_NAME_UPPERCASE, upper );

   replaceAll( templ, TEMPLATE_MEMBER_DECLARATION, generateMemberDecl( entity.Name, fields ) );
   replaceAll( templ, TEMPLATE_MEMBER_LIST, generateMemberList( entity.Name, fields, true ) );
   replaceAll( templ, TEMPLATE_MEMBER_LOAD, generateLoaders( entity.Name, fields, true ) );
   replaceAll( templ, TEMPLATE_MEMBER_PAIR, generateMemberPairs( entity.Name, fields, true ) );
   replaceAll( templ, TEMPLATE_MEMBER_PAIR_WITHOUT_PRIMARY, generateMemberPairs( entity.Name, fields, false ) );
   replaceAll( templ, TEMPLATE_MEMBER_UPDATE, generateUpdates( entity.Name, fields, false ) );
   replaceAll( templ, TEMPLATE_MEMBER_VALUES, generateMemberValues( entity.Name, fields, true ) );
   replaceAll( templ, TEMPLATE_PRIMARY_KEY_NAME, PrimaryKeyName );
   replaceAll( templ, TEMPLATE_PRIMARY_KEY_NAME_PRETTY, Common::Utils::prettify( PrimaryKeyName ) );
   replaceAll( templ, TEMPLATE_PRIMARY_KEY_TYPE, primaryKeyType );
}

void CodeGenerator::replaceUserTemplates( std::string& templ ) const
{
   auto userTemplates = mTemplateLookup.getTemplates();
   for( const auto& p : userTemplates )
   {
      replaceAll( templ, p.first, p.second );
   }
}
