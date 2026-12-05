cmake_minimum_required(VERSION 3.15)
project(vaawembly VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    main.cpp

    lexer/tokenizer.cpp

    compiler/compiler.cpp
)

add_executable(vaawembly ${SOURCES})

target_include_directories(vaawembly PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/main
    ${CMAKE_CURRENT_SOURCE_DIR}/lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/compiler
)