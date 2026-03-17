cmake_minimum_required(VERSION 3.16)
project(StremioPlayButtonHook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Force x64 if you are using a multi-arch generator
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Stremio is x64, please use an x64 generator.")
endif()

file(GLOB_RECURSE SRC_FILES
    "src/*.cpp"
    "src/*.h"
    "src/*.hpp"
)

# output binary
add_library(${PROJECT_NAME} SHARED ${SRC_FILES})

# precompiled headers
target_precompile_headers(${PROJECT_NAME} PRIVATE
    "src/includes.h"
)

# include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    "include/"
)

# link windows libraries
target_link_libraries(${PROJECT_NAME} PRIVATE User32.lib Gdi32.lib Shell32.lib)

