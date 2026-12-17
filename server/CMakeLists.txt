cmake_minimum_required(VERSION 3.24)
project(LiteCloudServer LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The game host currently targets Windows x64.")
endif()

option(LITECLOUD_BUILD_ASM "Assemble the optional x64 luma conversion primitive" ON)
include(FetchContent)
set(HTTPLIB_INSTALL OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(httplib URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.18.3.tar.gz)
FetchContent_Declare(json URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz)
FetchContent_MakeAvailable(httplib json)

add_executable(litecloud-server src/main_server.cpp src/game_launcher.cpp)
target_include_directories(litecloud-server PRIVATE include)
target_compile_features(litecloud-server PRIVATE cxx_std_20)
target_link_libraries(litecloud-server PRIVATE httplib::httplib nlohmann_json::nlohmann_json ws2_32)
if(MSVC)
    target_compile_options(litecloud-server PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(litecloud-server PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(LITECLOUD_BUILD_ASM)
    find_program(NASM_EXECUTABLE nasm REQUIRED)
    set(ASM_OBJECT "${CMAKE_CURRENT_BINARY_DIR}/fast_yuv.obj")
    add_custom_command(OUTPUT "${ASM_OBJECT}"
        COMMAND "${NASM_EXECUTABLE}" -f win64 -o "${ASM_OBJECT}" "${CMAKE_CURRENT_SOURCE_DIR}/src/fast_yuv.asm"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/fast_yuv.asm"
        VERBATIM)
    target_sources(litecloud-server PRIVATE "${ASM_OBJECT}")
endif()
