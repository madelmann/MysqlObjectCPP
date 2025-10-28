INCLUDE(${PROJECT_SOURCE_DIR}/CMake/Base.cmake)

SET(SOURCES
    CodeGenerator.cpp
    Generator.cpp
    Main.cpp
)

SET(HEADERS
    CodeGenerator.h
    Generator.h
)

SET(DEPENDENCIES
    Common
)

SET(MODULES
    json
    mysql
)

add_include(Common)

SET(EXECUTABLE_OUTPUT_PATH ${EXECUTABLE_OUTPUT_PATH}/Generator)
build_app(generator "${MODULES}")
