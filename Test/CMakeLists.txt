INCLUDE(${PROJECT_SOURCE_DIR}/CMake/Base.cmake)

SET(SOURCES
    Main.cpp
)

SET(HEADERS
)

SET(DEPENDENCIES
    Common
)

SET(MODULES
    json
    mysql
)

#add_include(Common)

SET(EXECUTABLE_OUTPUT_PATH ${EXECUTABLE_OUTPUT_PATH}/Test)
build_app(test "${MODULES}")
