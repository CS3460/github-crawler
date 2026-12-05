cmake_minimum_required(VERSION 3.20)
project(github_crawler VERSION 0.1.0 LANGUAGES CXX)


# Ubuntu 22.04 LTS has a broken cpp-httplib package, so we need to manually find it if the config file is not found.
find_package(httplib CONFIG QUIET)
if(NOT TARGET httplib::httplib)
    find_path(HTTPLIB_INCLUDE_DIR NAMES httplib.h REQUIRED)
    find_library(HTTPLIB_LIBRARY NAMES cpp-httplib REQUIRED)

    add_library(httplib::httplib UNKNOWN IMPORTED)
    set_target_properties(httplib::httplib PROPERTIES
        IMPORTED_LOCATION "${HTTPLIB_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${HTTPLIB_INCLUDE_DIR}"
        INTERFACE_COMPILE_DEFINITIONS
            "CPPHTTPLIB_OPENSSL_SUPPORT;CPPHTTPLIB_ZLIB_SUPPORT;CPPHTTPLIB_BROTLI_SUPPORT"
    )
endif()

find_package(nlohmann_json CONFIG REQUIRED)
find_package(GTest REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(github_crawler 
            src/main.cpp
            src/command_line_parser.cpp
            src/crawler_application.cpp
            src/command_line_parser.hpp
            src/crawler_application.hpp
            src/http_transport.cpp
            src/github_client.cpp
            src/repository_parser.cpp
            src/repository_store.cpp
            src/analyzer.cpp
            src/reporter.cpp
            src/exporter.cpp
            src/repository.hpp
            src/http_transport.hpp
            src/github_client.hpp
            src/repository_parser.hpp
            src/repository_store.hpp
            src/analyzer.hpp
            src/reporter.hpp
            src/exporter.hpp)

target_include_directories(github_crawler PRIVATE src)

target_compile_features(github_crawler PRIVATE cxx_std_20)
target_compile_options(github_crawler PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(github_crawler PRIVATE
                    httplib::httplib
                    nlohmann_json::nlohmann_json
)

include(CTest)
include(GoogleTest)
enable_testing()

add_executable(test_repository_store
    tests/test_repository_store.cpp
    src/repository_store.cpp
    src/repository.hpp
    src/repository_store.hpp
)
target_include_directories(test_repository_store PRIVATE src)
target_compile_features(test_repository_store PRIVATE cxx_std_20)
target_compile_options(test_repository_store PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_repository_store PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
gtest_discover_tests(test_repository_store WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_reporter
    tests/test_reporter.cpp
    src/reporter.cpp
    src/repository.hpp
    src/reporter.hpp
)
target_include_directories(test_reporter PRIVATE src)
target_compile_features(test_reporter PRIVATE cxx_std_20)
target_compile_options(test_reporter PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_reporter PRIVATE
    GTest::gtest_main
)
gtest_discover_tests(test_reporter WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_analyzer
    tests/test_analyzer.cpp
    src/analyzer.cpp
    src/repository.hpp
    src/analyzer.hpp
)
target_include_directories(test_analyzer PRIVATE src)
target_compile_features(test_analyzer PRIVATE cxx_std_20)
target_compile_options(test_analyzer PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_analyzer PRIVATE
    GTest::gtest_main
)
gtest_discover_tests(test_analyzer WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_exporter
    tests/test_exporter.cpp
    src/exporter.cpp
    src/repository.hpp
    src/exporter.hpp
)
target_include_directories(test_exporter PRIVATE src)
target_compile_features(test_exporter PRIVATE cxx_std_20)
target_compile_options(test_exporter PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_exporter PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
gtest_discover_tests(test_exporter WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_github_client
    tests/test_github_client.cpp
    src/github_client.cpp
    src/repository_parser.cpp
    src/repository.hpp
    src/http_transport.hpp
    src/github_client.hpp
    src/repository_parser.hpp
)
target_include_directories(test_github_client PRIVATE src)
target_compile_features(test_github_client PRIVATE cxx_std_20)
target_compile_options(test_github_client PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_github_client PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
gtest_discover_tests(test_github_client WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_command_line_parser
    tests/test_command_line_parser.cpp
    src/command_line_parser.cpp
    src/repository.hpp
    src/command_line_parser.hpp
)
target_include_directories(test_command_line_parser PRIVATE src)
target_compile_features(test_command_line_parser PRIVATE cxx_std_20)
target_compile_options(test_command_line_parser PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_command_line_parser PRIVATE GTest::gtest_main)
gtest_discover_tests(test_command_line_parser WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_crawler_application
    tests/test_crawler_application.cpp
    src/crawler_application.cpp
    src/command_line_parser.cpp
    src/github_client.cpp
    src/repository_parser.cpp
    src/repository_store.cpp
    src/analyzer.cpp
    src/reporter.cpp
    src/exporter.cpp
)
target_include_directories(test_crawler_application PRIVATE src)
target_compile_features(test_crawler_application PRIVATE cxx_std_20)
target_compile_options(test_crawler_application PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_crawler_application PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)
gtest_discover_tests(test_crawler_application WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
