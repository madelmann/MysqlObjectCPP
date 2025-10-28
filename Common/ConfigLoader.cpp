#include "ConfigLoader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <jsoncpp/json/json.h>

// Definitions for Config static members (class Config declared in ConfigLoader.h)
std::string Config::Database;
std::string Config::Host = "127.0.0.1";
std::string Config::Output;
std::string Config::Password;
int         Config::Port = 3306;
std::string Config::User;

std::string Config::toString()
{
    std::ostringstream ss;
    ss << "Database: '" << Config::Database << "', Host: '" << Config::Host << "', Output: '" << Config::Output << "', User: '" << Config::User << "'";
    return ss.str();
}

ConfigLoader::ConfigLoader(const std::string& filename)
    : mFilename(filename)
{
}

bool ConfigLoader::load()
{
    std::ifstream ifs(mFilename);
    if (!ifs.is_open()) {
        // File not found -> match original behavior: return false (no config loaded)
        return false;
    }

    // Parse JSON using JsonCpp
    Json::CharReaderBuilder readerBuilder;
    readerBuilder["collectComments"] = false;
    Json::Value root;
    std::string errs;

    bool ok = Json::parseFromStream(readerBuilder, ifs, &root, &errs);
    if (!ok) {
        throw std::runtime_error(std::string("ConfigLoader::load: JSON parse error: ") + errs);
    }

    // Database config: only overwrite if current value is empty / default
    if (root.isMember("Database") && root["Database"].isString()) {
        if (Config::Database.empty()) {
            Config::Database = root["Database"].asString();
        }
    }

    if (root.isMember("Host") && root["Host"].isString()) {
        if (Config::Host.empty()) {
            Config::Host = root["Host"].asString();
        }
    }

    if (root.isMember("Output") && root["Output"].isString()) {
        if (Config::Output.empty()) {
            Config::Output = root["Output"].asString();
        }
    }

    if (root.isMember("Password") && root["Password"].isString()) {
        if (Config::Password.empty()) {
            Config::Password = root["Password"].asString();
        }
    }

    if (root.isMember("Port")) {
        if (root["Port"].isInt()) {
            if (Config::Port == 0) {
                Config::Port = root["Port"].asInt();
            } else if (Config::Port == 3306 && root["Port"].asInt() != 0) {
                // If default left intact, allow overwrite
                Config::Port = root["Port"].asInt();
            }
        } else if (root["Port"].isString()) {
            try {
                int parsed = std::stoi(root["Port"].asString());
                Config::Port = parsed;
            } catch (...) {
                // ignore malformed port, keep existing
            }
        }
    }

    if (root.isMember("User") && root["User"].isString()) {
        if (Config::User.empty()) {
            Config::User = root["User"].asString();
        }
    }

    // Print current config (mirrors original Slang behavior)
    std::cout << Config::toString() << std::endl;

    return true;
}

void ConfigLoader::store() const
{
    // Build Json value
    Json::Value root;
    root["Database"] = Config::Database;
    root["Host"]     = Config::Host;
    root["Output"]   = Config::Output;
    root["Password"] = Config::Password;
    root["Port"]     = Config::Port;
    root["User"]     = Config::User;

    // Write to file
    std::ofstream ofs(mFilename, std::ios::out | std::ios::trunc);
    if (!ofs.is_open()) {
        throw std::runtime_error("ConfigLoader::store: failed to open file for writing: " + mFilename);
    }

    Json::StreamWriterBuilder writerBuilder;
    writerBuilder["commentStyle"] = "None";
    writerBuilder["indentation"] = "    "; // pretty print with 4 spaces

    std::string doc = Json::writeString(writerBuilder, root);
    ofs << doc;
    ofs.close();
}
