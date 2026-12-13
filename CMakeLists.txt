cmake_minimum_required(VERSION 3.20)
project(CollectionSearch)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SOURCES
        src/main.cpp
        src/Document.cpp
        src/Index.cpp
        src/Tokenizer.cpp
        src/SearchEngine.cpp
)

add_executable(csearch ${SOURCES})
target_include_directories(csearch PRIVATE include)

include(CTest)
if(BUILD_TESTING)
    add_executable(csearch_tests
            tests/SearchEngineTests.cpp
            src/Document.cpp
            src/Index.cpp
            src/Tokenizer.cpp
            src/SearchEngine.cpp
    )
    target_include_directories(csearch_tests PRIVATE include)
    if(MSVC)
        target_compile_options(csearch_tests PRIVATE /std:c++20 /utf-8)
    else()
        target_compile_options(csearch_tests PRIVATE -std=c++20)
    endif()
    add_test(NAME csearch_tests COMMAND csearch_tests)
endif()

if(MSVC)
    target_compile_options(csearch PRIVATE /std:c++20 /utf-8)
else()
    target_compile_options(csearch PRIVATE -std=c++20)
endif()

