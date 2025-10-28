INCLUDE(${PROJECT_SOURCE_DIR}/CMake/Base.cmake)

SET(SOURCES
    ConfigLoader.cpp
    DatatypeMapper.cpp
    EntityLookup.cpp
    FieldLookup.cpp
    Scanner.cpp
    TemplateLookup.cpp
    TokenLookup.cpp
    Utils.cpp
)

SET(HEADERS
    ConfigLoader.h
    Consts.h
    DatatypeMapper.h
    EntityLookup.h
    FieldLookup.h
    Scanner.h
    TemplateLookup.h
    TokenLookup.h
    Utils.h
)

SET(DEPENDENCIES
)

SET(MODULES
    mysql
    json
)

#add_include(Json)

build_static_lib(Common "${MODULES}")
