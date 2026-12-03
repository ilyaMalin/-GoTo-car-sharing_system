cmake_minimum_required(VERSION 4.4.0)
project(GoTo)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

find_package(SFML 3.1 COMPONENTS Graphics Window System Network CONFIG QUIET)

if(NOT SFML_FOUND)
    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML
        GIT_TAG 3.1.0
    )

    set(SFML_BUILD_EXAMPLES OFF CACHE INTERNAL "")
    set(SFML_BUILD_TESTS OFF CACHE INTERNAL "")
    set(SFML_BUILD_DOC OFF CACHE INTERNAL "")

    FetchContent_MakeAvailable(SFML)
endif()

find_package(SQLite3 REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
)

add_executable(GoTo
    ${SOURCES}
    ${HEADERS}
)

target_include_directories(GoTo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/UI
    ${CMAKE_CURRENT_SOURCE_DIR}/include/user
    ${CMAKE_CURRENT_SOURCE_DIR}/include/db
)

set_target_properties(GoTo PROPERTIES
    WIN32_EXECUTABLE OFF
)

target_link_libraries(GoTo PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Network
    SQLite3::SQLite3
)
include(CTest)

if(BUILD_TESTING)
    file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp"
    )

    set(TEST_APP_SOURCES ${SOURCES})
    list(FILTER TEST_APP_SOURCES EXCLUDE REGEX "/main\\.cpp$")

    foreach(TEST_SOURCE IN LISTS TEST_SOURCES)

        get_filename_component(TEST_NAME "${TEST_SOURCE}" NAME_WE)

        add_executable(${TEST_NAME}
            "${TEST_SOURCE}"
            ${TEST_APP_SOURCES}
        )

        target_include_directories(${TEST_NAME} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/include/UI
            ${CMAKE_CURRENT_SOURCE_DIR}/include/user
            ${CMAKE_CURRENT_SOURCE_DIR}/include/db
        )

        target_link_libraries(${TEST_NAME} PRIVATE
            SFML::Graphics
            SFML::Window
            SFML::System
            SFML::Network
            SQLite3::SQLite3
        )
        
        if(MSVC)
            target_compile_options(${TEST_NAME} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${TEST_NAME} PRIVATE -UNDEBUG)
        endif()

        add_test(
            NAME ${TEST_NAME}
            COMMAND ${TEST_NAME}
        )

    endforeach()

endif()