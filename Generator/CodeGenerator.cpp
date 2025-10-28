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

#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cstdlib>

#include "../_config_/Config.h"

using std::string;
using std::vector;
using std::map;

// Helper: replace all occurrences of 'from' with 'to' in s.
static void replaceAll(string& s, const string& from, const string& to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != string::npos) {
        s.replace(pos, from.length(), to);
        pos += to.length();
    }
}

// Helper: write text to file, throws on failure
static void writeFile(const string& filename, const string& text) {
    std::ofstream ofs(filename, std::ofstream::out | std::ofstream::trunc);
    if (!ofs.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + filename);
    }
    ofs << text;
    ofs.close();
}

void CodeGenerator::process() {
    // connect to database
    connect();

    // initialize lookups
    mEntityLookup = EntityLookup(mDatabaseHandle, Config::Database);
    mEntityLookup.fetchEntities();

    mTemplateLookup.fetchTemplates();

    // prepare output folders for lookups, tables and views
    prepareFolders();

    // generate files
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
    mDatabaseHandle = mysql_init(nullptr);
    if (!mDatabaseHandle) {
        throw std::runtime_error("mysql_init failed");
    }

    mDatabaseHandle = mysql_real_connect(mDatabaseHandle,
                                         Config::Host.c_str(),
                                         Config::User.c_str(),
                                         Config::Password.c_str(),
                                         Config::Database.c_str(),
                                         Config::Port,
                                         nullptr,
                                         0);

    if (!mDatabaseHandle) {
        throw std::runtime_error(std::string("failed to connect to database '") + Config::Database + "'");
    }
}

void CodeGenerator::disconnect() {
    if (mDatabaseHandle) {
        mysql_close(mDatabaseHandle);
        mDatabaseHandle = nullptr;
    }
}

void CodeGenerator::generateFunctions() const {
    auto entities = mEntityLookup.getFunctions();
    if (entities.empty()) {
        return;
    }

    // function template
    string baseTemplate = Scanner(CONFIG_DIRECTORY + "Function.txt").getText();

    string libraryImports = LINEBREAK;
    libraryImports += "// import all library files";
    libraryImports += LINEBREAK;

    int count = 0;
    for (const auto& pair : entities) {
        const EntityType& entity = pair.second;

        string templ = baseTemplate;

        replaceAll(templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify(entity.Name));
        replaceAll(templ, TEMPLATE_PARAMETER_DECLARATION, generateParameterDeclaration(entity.Name, entity.Fields, true));
        replaceAll(templ, TEMPLATE_PARAMETER_USAGE, generateParameterUsage(entity.Name, entity.Fields, true));
        replaceAll(templ, TEMPLATE_RETURN_TYPE, generateReturnType(entity.Fields));

        string outPath = Config::Output + "/Functions/" + Common::Utils::prettify(entity.Name) + ".os";
        writeFile(outPath, templ);

        libraryImports += "import " + Common::Utils::prettify(entity.Name) + ";" + LINEBREAK;

        ++count;
    }

    libraryImports += LINEBREAK;
    writeFile(Config::Output + "/Functions/All.os", libraryImports);

    std::cout << count << " function objects generated." << std::endl;
}

void CodeGenerator::generateProcedures() const {
    auto entities = mEntityLookup.getProcedures();
    if (entities.empty()) {
        return;
    }

    string baseTemplate = Scanner(CONFIG_DIRECTORY + "Procedure.txt").getText();

    string libraryImports = LINEBREAK;
    libraryImports += "// import all library files";
    libraryImports += LINEBREAK;

    int count = 0;
    for (const auto& pair : entities) {
        const EntityType& entity = pair.second;

        string templ = baseTemplate;

        replaceAll(templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify(entity.Name));
        replaceAll(templ, TEMPLATE_PARAMETER_DECLARATION, generateParameterDeclaration(entity.Name, entity.Fields));
        replaceAll(templ, TEMPLATE_PARAMETER_USAGE, generateParameterUsage(entity.Name, entity.Fields));

        string outPath = Config::Output + "/Procedures/" + Common::Utils::prettify(entity.Name) + ".os";
        writeFile(outPath, templ);

        libraryImports += "import " + Common::Utils::prettify(entity.Name) + ";" + LINEBREAK;

        ++count;
    }

    libraryImports += LINEBREAK;
    writeFile(Config::Output + "/Procedures/All.os", libraryImports);

    std::cout << count << " procedure objects generated." << std::endl;
}

string CodeGenerator::generateLoaders(const string& /*entityName*/, const vector<FieldEntry>& fields, bool usePrimaryKey) const {
    string result;

    for (const auto& field : fields) {
        if (!usePrimaryKey && field.RealName == PrimaryKeyName) continue;

        if (!result.empty()) result += LINEBREAK;

        result += MEMBER_LOAD_PREFIX + field.PrettyName + " = cast<" + field.PrettyType + ">( mysql_get_field_value( result, \"" + field.RealName + "\" ) );";
    }

    return result;
}

void CodeGenerator::generateLookups() {
    auto entities = mEntityLookup.getTables();
    if (entities.empty()) return;

    string baseTemplate = Scanner(CONFIG_DIRECTORY + "Lookup.txt").getText();

    string libraryImports = LINEBREAK;
    libraryImports += "// import all library files";
    libraryImports += LINEBREAK;

    int count = 0;
    for (const auto& kv : entities) {
        const string& name = kv.first;
        const EntityType& entity = kv.second;

        if (!entity.HasLookup) continue;

        string templ = baseTemplate;
        replaceAll(templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify(name));
        replaceAll(templ, TEMPLATE_ENUM_DECLARATION, generateEnumDeclarations(entity));
        replaceAll(templ, TEMPLATE_ENUM_MEMBERS, generateEnumMembers(entity));
        replaceAll(templ, TEMPLATE_ENUM_FROM_TOKEN, generateEnumFromToken(Common::Utils::prettify(name), entity));
        replaceAll(templ, TEMPLATE_ENUM_TO_TOKEN, generateEnumToToken(Common::Utils::prettify(name), entity));

        string outPath = Config::Output + "/Lookups/" + Common::Utils::prettify(name) + ".os";
        writeFile(outPath, templ);

        libraryImports += "import " + Common::Utils::prettify(name) + ";" + LINEBREAK;

        ++count;
    }

    libraryImports += LINEBREAK;
    writeFile(Config::Output + "/Lookups/All.os", libraryImports);

    std::cout << count << " lookup objects generated." << std::endl;

    if (count > 0) {
        string keyLookupTemplate = Scanner(CONFIG_DIRECTORY + "KeyLookup.txt").getText();
        // replace user templates in keyLookupTemplate
        // copy of replaceUserTemplates but local
        auto userTemplates = mTemplateLookup.getTemplates();
        for (const auto& p : userTemplates) {
            replaceAll(keyLookupTemplate, p.first, p.second);
        }

        writeFile(Config::Output + "/KeyLookup.os", keyLookupTemplate);
    }
}

string CodeGenerator::generateEnumDeclarations(const EntityType& entity) const {
    string result;
    const auto& tokens = entity.Tokens;
    for (size_t i = 0; i < tokens.size(); ++i) {
        const auto& t = tokens[i];
        if (!result.empty()) {
            if (i + 1 < tokens.size()) result += ",";
            result += LINEBREAK;
        }
        result += "    " + t.Token + " = " + std::to_string(t.Id);
    }
    return result + ";";
}

string CodeGenerator::generateEnumFromToken(const string& type, const EntityType& entity) const {
    string result;
    for (const auto& t : entity.Tokens) {
        if (!result.empty()) result += LINEBREAK;
        result += "        if ( token == \"" + t.Token + "\" ) return " + type + "." + t.Token + ";";
    }
    return result;
}

string CodeGenerator::generateEnumMembers(const EntityType& entity) const {
    string result;
    for (size_t i = 0; i < entity.Tokens.size(); ++i) {
        const auto& t = entity.Tokens[i];
        if (!result.empty()) {
            if (i + 1 < entity.Tokens.size()) result += ";";
            result += LINEBREAK;
        }
        result += "    public int " + t.Token + " const = " + std::to_string(t.Id);
    }
    return result + ";";
}

string CodeGenerator::generateEnumToToken(const string& type, const EntityType& entity) const {
    string result;
    for (const auto& t : entity.Tokens) {
        if (!result.empty()) result += LINEBREAK;
        result += "        if ( id == " + type + "." + t.Token + " ) return \"" + t.Token + "\";";
    }
    return result;
}

string CodeGenerator::generateMemberDecl(const string& /*entityName*/, const vector<FieldEntry>& fields) const {
    string result;
    for (const auto& field : fields) {
        if (!result.empty()) result += LINEBREAK;
        result += MEMBER_DECLARATION_PREFIX + field.PrettyType + " " + field.PrettyName + ";";
    }
    return result;
}

string CodeGenerator::generateMemberList(const string& /*entityName*/, const vector<FieldEntry>& fields, bool usePrimaryKey) const {
    string result;
    for (const auto& field : fields) {
        if (!usePrimaryKey && field.RealName == PrimaryKeyName) continue;
        if (!result.empty()) result += ", ";
        result += "`" + field.RealName + "`";
    }
    return result;
}

string CodeGenerator::generateMemberPairs(const string& /*entityName*/, const vector<FieldEntry>& fields, bool usePrimaryKey) const {
    string result;
    for (const auto& field : fields) {
        if (!usePrimaryKey && field.RealName == PrimaryKeyName) continue;
        if (!result.empty()) result += ", ";
        if (field.RealType == "datetime" || field.RealType == "timestamp") {
            result += "`" + field.RealName + "` = NULLIF('\" + " + field.PrettyName + " + \"', '')";
        } else {
            result += "`" + field.RealName + "` = '\" + " + field.PrettyName + " + \"'";
        }
    }
    return result;
}

string CodeGenerator::generateMemberValues(const string& /*entityName*/, const vector<FieldEntry>& fields, bool usePrimaryKey) const {
    string result;
    for (const auto& field : fields) {
        if (!usePrimaryKey && field.RealName == PrimaryKeyName) continue;
        if (!result.empty()) result += ", ";
        if (field.RealType == "datetime" || field.RealType == "timestamp") {
            result += "NULLIF('\" + " + field.PrettyName + " + \"', '')";
        } else {
            result += "'\" + " + field.PrettyName + " + \"'";
        }
    }
    return result;
}

string CodeGenerator::generateParameterDeclaration(const string& /*entityName*/, const vector<FieldEntry>& fields, bool /*skipFirst*/) const {
    string result;
    for (const auto& field : fields) {
        if (field.PrettyName.empty()) continue; // return type in Slang had no PrettyName
        if (!result.empty()) result += " ";
        result += field.PrettyType + " " + field.PrettyName + ",";
    }
    return result;
}

string CodeGenerator::generateParameterUsage(const string& /*entityName*/, const vector<FieldEntry>& fields, bool /*skipFirst*/) const {
    string result;
    for (const auto& field : fields) {
        if (field.PrettyName.empty()) continue;
        if (!result.empty()) result += ", ";
        if (field.RealType == "datetime" || field.RealType == "timestamp") {
            result += "NULLIF('\" + " + field.PrettyName + " + \"', '')";
        } else {
            result += "'\" + " + field.PrettyName + " + \"'";
        }
    }
    return result;
}

string CodeGenerator::generateReturnType(const vector<FieldEntry>& fields) const {
    for (const auto& field : fields) {
        // the Slang code used the first field as the return type for functions
        return field.PrettyType;
    }
    throw std::runtime_error("invalid return type");
}

void CodeGenerator::generateTables() {
    auto entities = mEntityLookup.getTables();
    if (entities.empty()) return;

    string baseTemplateWithId = Scanner(CONFIG_DIRECTORY + "table_with_id.txt").getText();
    string baseTemplateWithoutId = Scanner(CONFIG_DIRECTORY + "table_without_id.txt").getText();

    string libraryImports = LINEBREAK;
    libraryImports += "// import all library files";
    libraryImports += LINEBREAK;

    FieldEntry idField(PrimaryKeyName, "Id", "int", "int");

    int count = 0;
    for (const auto& kv : entities) {
        const string& name = kv.first;
        const EntityType& entity = kv.second;

        string templ;
        // find if idField exists in entity.Fields by RealName
        bool hasId = false;
        for (const auto& f : entity.Fields) {
            if (f.RealName == PrimaryKeyName) { hasId = true; break; }
        }

        if (hasId) templ = baseTemplateWithId;
        else templ = baseTemplateWithoutId;

        // replace special and user templates
        replaceSpecialTemplates(templ, entity);
        replaceUserTemplates(templ);

        string outPath = Config::Output + "/Tables/" + Common::Utils::prettify(name) + ".os";
        writeFile(outPath, templ);

        libraryImports += "import " + Common::Utils::prettify(name) + ";" + LINEBREAK;

        ++count;
    }

    libraryImports += LINEBREAK;
    writeFile(Config::Output + "/Tables/All.os", libraryImports);

    std::cout << count << " table objects generated." << std::endl;
}

string CodeGenerator::generateUpdates(const string& /*entityName*/, const vector<FieldEntry>& /*fields*/, bool /*usePrimaryKey*/) const {
    return MEMBER_LOAD_PREFIX + "// UPDATE: not yet implemented";
}

void CodeGenerator::generateViews() {
    auto entities = mEntityLookup.getViews();
    if (entities.empty()) return;

    string baseTemplateWithId = Scanner(CONFIG_DIRECTORY + "view_with_id.txt").getText();
    string baseTemplateWithoutId = Scanner(CONFIG_DIRECTORY + "view_without_id.txt").getText();

    string libraryImports = LINEBREAK;
    libraryImports += "// import all library files";
    libraryImports += LINEBREAK;

    FieldEntry idField(PrimaryKeyName, "Id", "int", "int");

    int count = 0;
    for (const auto& kv : entities) {
        const string& name = kv.first;
        const EntityType& entity = kv.second;

        string templ;
        bool hasId = false;
        for (const auto& f : entity.Fields) {
            if (f.RealName == PrimaryKeyName) { hasId = true; break; }
        }

        templ = hasId ? baseTemplateWithId : baseTemplateWithoutId;

        replaceSpecialTemplates(templ, entity);
        replaceUserTemplates(templ);

        string outPath = Config::Output + "/Views/" + Common::Utils::prettify(name) + ".os";
        writeFile(outPath, templ);

        libraryImports += "import " + Common::Utils::prettify(name) + ";" + LINEBREAK;

        ++count;
    }

    libraryImports += LINEBREAK;
    writeFile(Config::Output + "/Views/All.os", libraryImports);

    std::cout << count << " view objects generated." << std::endl;
}

void CodeGenerator::prepareFolders() {
    // create required folders using mkdir -p for portability
    std::string cmd;
    cmd = "mkdir -p " + ::Config::Output + "/Lookups";
    std::system(cmd.c_str());
    cmd = "mkdir -p " + ::Config::Output + "/Tables";
    std::system(cmd.c_str());
    cmd = "mkdir -p " + ::Config::Output + "/Views";
    std::system(cmd.c_str());
    cmd = "mkdir -p " + ::Config::Output + "/Functions";
    std::system(cmd.c_str());
    cmd = "mkdir -p " + ::Config::Output + "/Procedures";
    std::system(cmd.c_str());
}

void CodeGenerator::replaceSpecialTemplates(string& templ, const EntityType& entity) {
    const auto& fields = entity.Fields;

    string primaryKeyType;
    for (const auto& field : fields) {
        if (field.RealName == PrimaryKeyName) {
            primaryKeyType = field.PrettyType;
            break;
        }
    }

    replaceAll(templ, TEMPLATE_ENTITY_NAME, entity.Name);
    replaceAll(templ, TEMPLATE_ENTITY_NAME_PRETTY, Common::Utils::prettify(entity.Name));
    // uppercase helper
    string upper = entity.Name;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c){ return std::toupper(c); });
    replaceAll(templ, TEMPLATE_ENTITY_NAME_UPPERCASE, upper);

    replaceAll(templ, TEMPLATE_MEMBER_DECLARATION, generateMemberDecl(entity.Name, fields));
    replaceAll(templ, TEMPLATE_MEMBER_LIST, generateMemberList(entity.Name, fields, true));
    replaceAll(templ, TEMPLATE_MEMBER_LOAD, generateLoaders(entity.Name, fields, true));
    replaceAll(templ, TEMPLATE_MEMBER_PAIR, generateMemberPairs(entity.Name, fields, true));
    replaceAll(templ, TEMPLATE_MEMBER_PAIR_WITHOUT_PRIMARY, generateMemberPairs(entity.Name, fields, false));
    replaceAll(templ, TEMPLATE_MEMBER_UPDATE, generateUpdates(entity.Name, fields, false));
    replaceAll(templ, TEMPLATE_MEMBER_VALUES, generateMemberValues(entity.Name, fields, true));
    replaceAll(templ, TEMPLATE_PRIMARY_KEY_NAME, PrimaryKeyName);
    replaceAll(templ, TEMPLATE_PRIMARY_KEY_NAME_PRETTY, Common::Utils::prettify(PrimaryKeyName));
    replaceAll(templ, TEMPLATE_PRIMARY_KEY_TYPE, primaryKeyType);
}

void CodeGenerator::replaceUserTemplates(string& templ) const {
    auto userTemplates = mTemplateLookup.getTemplates();
    for (const auto& p : userTemplates) {
        replaceAll(templ, p.first, p.second);
    }
}
