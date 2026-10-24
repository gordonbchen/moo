cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_COMPILER "clang++")
project(nightfury CXX C)

if (NOT CMAKE_BUILD_TYPE)
   set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif ()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Release" "Debug" "RelWithDebInfo"  )
# Enforce modern C++ standard (LLVM 15+ requires at least C++17; C++20 recommended)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for language servers (clangd, bear, ccls)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BISON_EXECUTABLE "/usr/bin/bison")
#set(BISON_EXECUTABLE "/opt/homebrew/opt/bison/bin/bison")
# ------------------------------------------------------------------------------
# Find LLVM Package
# ------------------------------------------------------------------------------
# If LLVM is installed in a non-standard location (e.g., Homebrew on macOS or a custom build),
# pass -DLLVM_DIR=/path/to/llvm/lib/cmake/llvm to cmake.
execute_process(
    COMMAND brew --prefix llvm@22
    OUTPUT_VARIABLE LLVM_PREFIX
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
list(APPEND CMAKE_PREFIX_PATH "${LLVM_PREFIX}")

find_package(LLVM REQUIRED CONFIG)
find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

# Define input files
set(PARSER_Y ${CMAKE_CURRENT_SOURCE_DIR}/grammar.y)
set(LEXER_L  ${CMAKE_CURRENT_SOURCE_DIR}/scanner.lex)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

# Include LLVM CMake modules for helper functions
list(APPEND CMAKE_MODULE_PATH "${LLVM_DIR}")
include(AddLLVM)

# Apply LLVM preprocessor definitions (-D__STDC_LIMIT_MACROS, etc.)
add_definitions(${LLVM_DEFINITIONS})

# Generate Bison parser source and header
# Output: ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp and parser.hpp
bison_target(
    MyParser
    ${PARSER_Y}
    ${CMAKE_CURRENT_BINARY_DIR}/grammar.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/grammar.h
	COMPILE_FLAGS "-d --debug --header=${CMAKE_CURRENT_BINARY_DIR}/grammar.h"
)

# Generate Flex lexer source
# Output: ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
flex_target(
    MyLexer
    ${LEXER_L}
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
	COMPILE_FLAGS "--bison-bridge"
  )

# Instruct Flex to depend on the Bison target (ensures parser.hpp is generated first)
add_flex_bison_dependency(MyLexer MyParser)

# ------------------------------------------------------------------------------
# Target Definition
# ------------------------------------------------------------------------------
add_executable(nightfury
  ast.C           main.C          parser.C
  ${BISON_MyParser_OUTPUTS}
  ${FLEX_MyLexer_OUTPUTS}
)

# Attach LLVM include directories to the target
target_include_directories(nightfury PRIVATE
  ${LLVM_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link mapped LLVM libraries to your executable
target_link_libraries(nightfury PRIVATE LLVM)

find_package(Doxygen)

if(DOXYGEN_FOUND)
    # Optional: Customize Doxygen configuration variables
    set(DOXYGEN_PROJECT_NAME "Nightfury")
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_MAN NO)
    
    # Add a custom target to build documentation
    # Usage: cmake --build . --target docs
    doxygen_add_docs(
        docs
        ${CMAKE_CURRENT_SOURCE_DIR}
		CONFIG_FILE ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
        COMMENT "Generating API documentation with Doxygen"
    )
else()
    message(WARNING "Doxygen not found. Documentation target will not be created.")
endif()
