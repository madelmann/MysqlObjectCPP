
function(build_shared_lib target modules)

    _handle_modules_pre_linker("${modules}")

    add_library(${target} SHARED ${SOURCES} ${HEADERS})

    LIST(LENGTH DEPENDENCIES num_dependencies)
    if ( num_dependencies GREATER 0 )
        target_link_libraries(${target} ${DEPENDENCIES})
    endif()

    _handle_modules_post_linker("${modules}" ${target})

endfunction()


function(build_static_lib target modules)

    _handle_modules_pre_linker("${modules}")

    add_library(${target} STATIC ${SOURCES} ${HEADERS})

    LIST(LENGTH DEPENDENCIES num_dependencies)
    if ( num_dependencies GREATER 0 )
        target_link_libraries(${target} ${DEPENDENCIES})
    endif()

    _handle_modules_post_linker("${modules}" ${target})

endfunction()


function(build_app target modules)

    _handle_modules_pre_linker("${modules}")

    SET(CMAKE_CXX_FLAGS "-Wl,--as-needed")

    add_executable(${target} ${SOURCES} ${HEADERS})

    # link against specified libs
    target_link_libraries(${target} ${DEPENDENCIES})

    _handle_modules_post_linker("${modules}" ${target})

endfunction()


function(_handle_modules_pre_linker modules)

    list(FIND modules "base64" found)
    if ( ${found} GREATER -1 )
        _handle_pre_base64()
    endif()

    list(FIND modules "curl" found)
    if ( ${found} GREATER -1 )
        _handle_pre_curl()
    endif()

    list(FIND modules "json" found)
    if ( ${found} GREATER -1 )
        _handle_pre_json()
    endif()

    list(FIND modules "mq" found)
    if ( ${found} GREATER -1 )
        _handle_pre_mq()
    endif()

    list(FIND modules "mysql" found)
    if ( ${found} GREATER -1 )
        _handle_pre_mysql()
    endif()

    list(FIND modules "yaml" found)
    if ( ${found} GREATER -1 )
        _handle_pre_yaml()
    endif()

endfunction()


function(_handle_modules_post_linker modules target)

    list(FIND modules "base64" found)
    if ( ${found} GREATER -1 )
        _handle_post_base64(${target})
    endif()

    list(FIND modules "curl" found)
    if ( ${found} GREATER -1 )
        _handle_post_curl(${target})
    endif()

    list(FIND modules "json" found)
    if ( ${found} GREATER -1 )
        _handle_post_json(${target})
    endif()

    list(FIND modules "mq" found)
    if ( ${found} GREATER -1 )
        _handle_post_mq(${target})
    endif()

    list(FIND modules "mysql" found)
    if ( ${found} GREATER -1 )
        _handle_post_mysql(${target})
    endif()

    list(FIND modules "yaml" found)
    if ( ${found} GREATER -1 )
        _handle_post_yaml(${target})
    endif()

endfunction()

###############################
### BASE64

function(_base64_check_existence)

    # make sure the appropriate environment variable is set!
    if("${BUILD_BASE64_INC}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_BASE64_INC needed for base64!")
    endif()

    if("${BUILD_BASE64_LIB}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_BASE64_LIB needed for base64!")
    endif()

endfunction()


function(_handle_post_base64 TARGET)

    _base64_check_existence()
    target_link_directories(${TARGET} PRIVATE ${BUILD_BASE64_LIB})
    target_link_libraries(${TARGET} base64cpp)

endfunction()


function(_handle_pre_base64)

    _base64_check_existence()
    include_directories(${BUILD_BASE64_INC})

endfunction()

### CURL
###############################

###############################
### CURL

function(_curl_check_existence)

    # make sure the appropriate environment variable is set!
    if("${BUILD_CURL_INC}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_CURL_INC needed for curl!")
    endif()

    if("${BUILD_CURL_LIB}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_CURL_LIB needed for curl!")
    endif()

endfunction()


function(_handle_post_curl TARGET)

    _curl_check_existence()
    target_link_directories(${TARGET} PRIVATE ${BUILD_CURL_LIB})
    target_link_libraries(${TARGET} curlcpp curl)

endfunction()


function(_handle_pre_curl)

    _curl_check_existence()
    include_directories(${BUILD_CURL_INC})

endfunction()

### CURL
###############################

###############################
### JSON

function(_could_not_find_json)
    MESSAGE(STATUS "Could not find (the correct version of) JSON.")

    MESSAGE(FATAL_ERROR "MysqlObjectCPP currently requires ${JSON_PACKAGE_NAME}\n")
endfunction()


function(_json_check_existence)

    #set(JSON_PACKAGE_NAME "jsoncpp")

    #find_package(${JSON_PACKAGE_NAME} REQUIRED)

    # make sure the appropriate environment variable is set!
    #if(NOT JSON_FOUND)
    #    MESSAGE( STATUS "JSON_FOUND: ${JSON_FOUND}" )
    #    MESSAGE( STATUS "JSON_INCLUDE_DIR: ${JSON_INCLUDE_DIR}" )

    #    _could_not_find_json()
    #endif()

    # make sure the appropriate environment variable is set!
    if("${BUILD_JSON_INC}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_JSON_INC needed for mysql!")
    endif()

    if("${BUILD_JSON_LIB}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_JSON_LIB needed for mysql!")
    endif()

endfunction()


function(_handle_post_json TARGET)

    # for a proper library this also setups any required include directories or other compilation options
    _json_check_existence()
    target_link_directories(${TARGET} PRIVATE ${BUILD_JSON_LIB})
    target_link_libraries(${TARGET} jsoncpp)    # using jsoncpp

endfunction()


function(_handle_pre_json)

    _json_check_existence()
    include_directories(${JSON_INCLUDE_DIR})

endfunction()

### JSON
###############################

###############################
### MARIADB

function(_mysql_check_existence)

    # make sure the appropriate environment variable is set!
    if("${BUILD_MARIADB_INC}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_MARIADB_INC needed for mysql!")
    endif()

    if("${BUILD_MARIADB_LIB}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_MARIADB_LIB needed for mysql!")
    endif()

endfunction()


function(_handle_post_mysql TARGET)

    _mysql_check_existence()
    target_link_directories(${TARGET} PRIVATE ${BUILD_MARIADB_LIB})
    target_link_libraries(${TARGET} mariadbclient)

endfunction()


function(_handle_pre_mysql)

    _mysql_check_existence()
    include_directories(${BUILD_MARIADB_INC})

endfunction()

### MARIADB
###############################

###############################
### MQ

function(_mq_check_existence)

    # make sure the appropriate environment variable is set!
    if("${BUILD_MQ_INC}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_MQ_INC needed for mq!")
    endif()

    if("${BUILD_MQ_LIB}" STREQUAL "")
        MESSAGE(FATAL_ERROR "BUILD_MQ_LIB needed for mq!")
    endif()

endfunction()


function(_handle_post_mq TARGET)

    _mq_check_existence()
    target_link_directories(${TARGET} PRIVATE ${BUILD_MQ_LIB})
    target_link_libraries(${TARGET} mqcpp)

endfunction()


function(_handle_pre_mq)

    _mq_check_existence()
    include_directories(${BUILD_MQ_INC})

endfunction()

### MQ
###############################

###############################
### YAML

function(_could_not_find_yaml)
    MESSAGE(STATUS "Could not find (the correct version of) YAML.")

    MESSAGE(FATAL_ERROR "MysqlObjectCPP currently requires ${YAML_PACKAGE_NAME}\n")
endfunction()


function(_yaml_check_existence)

    set(YAML_PACKAGE_NAME "yaml-cpp")

    find_package(${YAML_PACKAGE_NAME} REQUIRED)

    # make sure the appropriate environment variable is set!
    if(NOT YAML_FOUND)
        MESSAGE( STATUS "YAML_FOUND: ${YAML_FOUND}" )
        MESSAGE( STATUS "YAML_INCLUDE_DIR: ${YAML_INCLUDE_DIR}" )

        _could_not_find_yaml()
    endif()

endfunction()


function(_handle_post_yaml TARGET)

    # for a proper library this also setups any required include directories or other compilation options
    _yaml_check_existence()
    target_link_directories(${TARGET} PRIVATE ${YAML_INCLUDE_DIR})
    target_link_libraries(${TARGET} yaml-cpp)    # using yaml-cpp

endfunction()


function(_handle_pre_yaml)

    _yaml_check_existence()
    include_directories(${YAML_INCLUDE_DIR})

endfunction()

### YAML
###############################
