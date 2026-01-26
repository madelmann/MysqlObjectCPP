
#pragma once

// Library includes
#include <string>


#if defined( _WIN32 ) || defined( _WIN64 )
const std::string LINEBREAK = "\r\n";
#else
const std::string LINEBREAK = "\n";
#endif

const std::string APP_COPYRIGHT = "Copyright © 2025 Michael Adelmann";
const std::string APP_NAME      = "MysqlObjectCPP";
const std::string APP_VERSION   = "v0.1.0";

const std::string CONFIG_DIRECTORY = "_config_/";

const std::string TEMPLATE_ENTITY_NAME                 = "#ENTITY_NAME#";
const std::string TEMPLATE_ENTITY_NAME_PRETTY          = "#ENTITY_NAME_PRETTY#";
const std::string TEMPLATE_ENTITY_NAME_UPPERCASE       = "#ENTITY_NAME_UPPERCASE#";
const std::string TEMPLATE_ENTITY_POSTFIX              = "#ENTITY_POSTFIX#";
const std::string TEMPLATE_ENTITY_PREFIX               = "#ENTITY_PREFIX#";
const std::string TEMPLATE_ENUM_DECLARATION            = "#ENUM_DECLARATION#";
const std::string TEMPLATE_ENUM_FROM_TOKEN             = "#ENUM_FROM_TOKEN#";
const std::string TEMPLATE_ENUM_MEMBERS                = "#ENUM_MEMBERS#";
const std::string TEMPLATE_ENUM_TO_TOKEN               = "#ENUM_TO_TOKEN#";
const std::string TEMPLATE_MEMBER_DECLARATION          = "#MEMBER_DECLARATION#";
const std::string TEMPLATE_MEMBER_INSERT               = "#MEMBER_INSERT#";
const std::string TEMPLATE_MEMBER_LIST                 = "#MEMBER_LIST#";
const std::string TEMPLATE_MEMBER_LOAD                 = "#MEMBER_LOAD#";
const std::string TEMPLATE_MEMBER_PAIR                 = "#MEMBER_PAIR#";
const std::string TEMPLATE_MEMBER_PAIR_WITHOUT_PRIMARY = "#MEMBER_PAIR_WITHOUT_PRIMARY#";
const std::string TEMPLATE_MEMBER_UPDATE               = "#MEMBER_UPDATE#";
const std::string TEMPLATE_MEMBER_VALUES               = "#MEMBER_VALUES#";
const std::string TEMPLATE_PARAMETER_DECLARATION       = "#PARAMETER_DECLARATION#";
const std::string TEMPLATE_PARAMETER_USAGE             = "#PARAMETER_USAGE#";
const std::string TEMPLATE_PRIMARY_KEY_NAME            = "#PRIMARY_KEY_NAME#";
const std::string TEMPLATE_PRIMARY_KEY_NAME_PRETTY     = "#PRIMARY_KEY_NAME_PRETTY#";
const std::string TEMPLATE_PRIMARY_KEY_TYPE            = "#PRIMARY_KEY_TYPE#";
const std::string TEMPLATE_RETURN_TYPE                 = "#RETURN_TYPE#";
