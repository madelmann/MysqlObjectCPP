INCLUDE(${PROJECT_SOURCE_DIR}/CMake/Base.cmake)

SET(SOURCES
    Exporter.cpp
)

SET(HEADERS
)

SET(DEPENDENCIES
    Common
)

#SET(MODULES
#)

add_include(Common)

SET(EXECUTABLE_OUTPUT_PATH ${EXECUTABLE_OUTPUT_PATH}/Exporter)
build_app(exporter "${MODULES}")
