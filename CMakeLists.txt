cmake_minimum_required(VERSION 3.28)

project(canopeek
    VERSION 1.0.0
    LANGUAGES CXX
)

option(CANOPEEK_BUILD_TESTS "Build the Criterion test suite" ON)
option(CANOPEEK_STATIC "Link the C++ runtime statically (release builds)" OFF)

include(FetchContent)
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_program(CTAGS_EXECUTABLE ctags)
if(NOT CTAGS_EXECUTABLE)
    message(STATUS "ctags not found: symbol outline requires universal-ctags at runtime")
endif()

FetchContent_Declare(ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
    GIT_SHALLOW TRUE
    SYSTEM
)
FetchContent_MakeAvailable(ftxui)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.5.1
    GIT_SHALLOW TRUE
    SYSTEM
)
FetchContent_MakeAvailable(tomlplusplus)

file(GLOB CANOPEEK_LIBRARY_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
list(FILTER CANOPEEK_LIBRARY_SOURCES EXCLUDE REGEX "/main\\.cpp$")

add_executable(canopeek
    src/main.cpp
    ${CANOPEEK_LIBRARY_SOURCES}
)

set_target_properties(canopeek PROPERTIES
    OUTPUT_NAME cpk
)

target_compile_options(canopeek
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
)

target_include_directories(canopeek
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_definitions(canopeek
    PRIVATE
        CANOPEEK_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(canopeek
    PRIVATE
        ftxui::screen
        ftxui::dom
        ftxui::component
        tomlplusplus::tomlplusplus
)

if(CANOPEEK_STATIC)
    target_link_options(canopeek PRIVATE -static-libstdc++ -static-libgcc)
endif()

install(TARGETS canopeek RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(CANOPEEK_BUILD_TESTS)
    file(GLOB CANOPEEK_TEST_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/test_*.cpp)

    if(CANOPEEK_TEST_SOURCES)
        enable_testing()

        find_package(PkgConfig REQUIRED)
        pkg_check_modules(CRITERION REQUIRED IMPORTED_TARGET criterion)

        add_executable(canopeek_tests
            ${CANOPEEK_TEST_SOURCES}
            ${CANOPEEK_LIBRARY_SOURCES}
        )

        target_compile_options(canopeek_tests
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wshadow
                -Wconversion
        )

        target_include_directories(canopeek_tests
            PRIVATE
                ${PROJECT_SOURCE_DIR}/include
        )

        target_link_libraries(canopeek_tests
            PRIVATE
                ftxui::screen
                ftxui::dom
                ftxui::component
                tomlplusplus::tomlplusplus
                PkgConfig::CRITERION
        )

        add_test(NAME canopeek_tests COMMAND canopeek_tests)
    endif()
endif()
