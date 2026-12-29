cmake_minimum_required(VERSION 3.20)
project(MiniCC VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MINICC_BUILD_TESTS "Build MiniCC tests" ON)
option(MINICC_BUILD_API "Build the HTTP API server" ON)

include(FetchContent)

set(HTTPLIB_REQUIRE_OPENSSL OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI OFF CACHE BOOL "" FORCE)
set(HTTPLIB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(HTTPLIB_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE INTERNAL "")

if(MINICC_BUILD_API)
    FetchContent_Declare(
        cpp_httplib
        URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.18.3.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(cpp_httplib nlohmann_json)
    find_package(Threads REQUIRED)
endif()

add_library(minicc_lib
    src/common/Diagnostics.cpp
    src/common/Compiler.cpp
    src/lexer/Lexer.cpp
    src/ast/Ast.cpp
    src/parser/Parser.cpp
    src/semantic/Semantic.cpp
    src/ir/IR.cpp
    src/codegen/CodeGen.cpp
)
target_include_directories(minicc_lib PUBLIC include)
target_compile_options(minicc_lib PRIVATE
    $<$<CXX_COMPILER_ID:Clang,GNU,AppleClang>:-Wall;-Wextra;-Wpedantic>
)

add_executable(minicc src/main.cpp)
target_link_libraries(minicc PRIVATE minicc_lib)

enable_testing()
if(MINICC_BUILD_TESTS)
    add_executable(minicc_tests tests/CompilerTests.cpp)
    target_link_libraries(minicc_tests PRIVATE minicc_lib)
    add_test(NAME minicc_tests COMMAND minicc_tests)
endif()

if(MINICC_BUILD_API)
    add_library(minicc_api_lib
        src/api/ApiServer.cpp
        src/api/ApiErrors.cpp
        src/api/ApiSerialization.cpp
        src/api/HttpResponse.cpp
        src/api/RequestHandler.cpp
    )
    target_include_directories(minicc_api_lib PUBLIC include)
    target_link_libraries(minicc_api_lib
        PUBLIC minicc_lib httplib::httplib nlohmann_json::nlohmann_json Threads::Threads
    )
    target_compile_options(minicc_api_lib PRIVATE
        $<$<CXX_COMPILER_ID:Clang,GNU,AppleClang>:-Wall;-Wextra;-Wpedantic>
    )

    add_executable(minicc-api src/api/main.cpp)
    target_link_libraries(minicc-api PRIVATE minicc_api_lib)

    if(MINICC_BUILD_TESTS)
        add_executable(minicc_api_tests tests/ApiTests.cpp)
        target_link_libraries(minicc_api_tests PRIVATE minicc_api_lib)
        add_test(NAME minicc_api_tests COMMAND minicc_api_tests)
    endif()
endif()
