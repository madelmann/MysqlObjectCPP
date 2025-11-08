
// Standard
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <mariadb/mysql.h>

// Project (Common)
#include "../Common/ConfigLoader.h"

// Local generator
#include "../projects/generated/cryptofox/libs/Database/Driver.hpp"
#include "../projects/generated/cryptofox/libs/Database/Functions/GetParameter.hpp"
#include "../projects/generated/cryptofox/libs/Database/Lookups/Broker.hpp"
#include "../projects/generated/cryptofox/libs/Database/Procedures/SetParameter.hpp"
#include "../projects/generated/cryptofox/libs/Database/Tables/Broker.hpp"
#include "../projects/generated/cryptofox/libs/Database/Views/VParameter.hpp"
#include "../projects/generated/cryptofox/libs/Database/KeyLookup.hpp"


MYSQL* mDatabaseHandle{nullptr};

void connect()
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

void disconnect()
{
    if (mDatabaseHandle) {
        mysql_close(mDatabaseHandle);
        mDatabaseHandle = nullptr;
    }
}

// Minimal command-line parser:
// - options are long form: --database, --host, --output, --password, --port, --user, --version, --help
// - a single optional positional argument is accepted as the config directory (cfg); defaults to "."
static std::map<std::string, std::string> parseArguments(int argc, char** argv, std::string& outConfigDir, bool& outPrintHelp, bool& outPrintVersion)
{
    std::map<std::string, std::string> opts;
    outPrintHelp = false;
    outPrintVersion = false;
    outConfigDir = ".";

    for (int i = 1; i < argc; ++i) {
        std::string a(argv[i]);

        if (a.size() >= 2 && a[0] == '-' && a[1] == '-') {
            std::string key = a.substr(2);

            if (key == "help") {
                outPrintHelp = true;
            }
            else if (key == "version") {
                outPrintVersion = true;
            }
            else if (key == "database" || key == "host" || key == "output" || key == "password" || key == "port" || key == "user") {
                // take next token as value
                if (i + 1 < argc) {
                    std::string val(argv[++i]);
                    opts[key] = val;
                }
                else {
                    std::cerr << "Missing value for option --" << key << std::endl;
                }
            }
            else {
                // unknown option
                std::cerr << "Unknown option: " << a << std::endl;
            }
        }
        else {
            // positional - treat first positional as config directory
            if (outConfigDir == ".") {
                outConfigDir = a;
            }
        }
    }

    return opts;
}

// Entry point for the generator workflow
int main(int argc, char** argv)
{
    // Parse args
    std::string cfgDir;
    bool wantHelp = false;
    bool wantVersion = false;
    auto opts = parseArguments(argc, argv, cfgDir, wantHelp, wantVersion);


    try {
        // Load config from cfgDir/generate.json if present
        std::string cfgPath = cfgDir;
        if (!cfgPath.empty() && cfgPath.back() == '/') {
            cfgPath.pop_back();
        }
        std::string cfgFile = cfgPath + "/generate.json";

        ConfigLoader loader(cfgFile);
        loader.load();

        // Initialize database connection
        connect();

        // Perform database operations

        // function class
        //std::cout << SetParameter( mDatabaseHandle, "Cpp" ) << std::endl;

        // lookup class
        Broker en = Broker::BITPANDAPRO;
        std::cout << BrokerConverter::ToToken(en) << std::endl;

        // procedure class
        //CreateSessionId( mDatabaseHandle, "Cpp" );

        // table class
        TBrokerCollection brokers(mDatabaseHandle, "SELECT * FROM broker");
        std::cout << "Number of brokers: " << brokers.size() << std::endl;

        for ( const auto& broker : brokers ) {
            std::cout << broker.toString() << std::endl;
        }

        // view class
        VParameterCollection parameters(mDatabaseHandle, "SELECT * FROM v_parameter");
        std::cout << "Number of parameters: " << parameters.size() << std::endl;

        for ( const auto& parameter : parameters ) {
            std::cout << parameter.toString() << std::endl;
        }

        // Disconnect from database
        disconnect();

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return -1;
    }
    catch (const char* msg) {
        std::cerr << "Exception: " << msg << std::endl;
        return -1;
    }
    catch (...) {
        std::cerr << "Exception: caught unknown exception" << std::endl;
        return -1;
    }
}
