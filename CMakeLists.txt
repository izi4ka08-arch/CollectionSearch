cmake_minimum_required(VERSION 3.20)
project(CollectionSearch LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SOURCES
        src/main.cpp
        src/Document.cpp
        src/Index.cpp
        src/Tokenizer.cpp
        src/DocumentExtractor.cpp
        src/SearchEngine.cpp
)

add_library(miniz STATIC
        third_party/miniz/miniz.c
        third_party/miniz/miniz_tdef.c
        third_party/miniz/miniz_tinfl.c
        third_party/miniz/miniz_zip.c
)
target_include_directories(miniz PUBLIC third_party/miniz)
target_compile_definitions(miniz PUBLIC MINIZ_NO_ARCHIVE_WRITING_APIS)

add_library(tinyxml2 STATIC third_party/tinyxml2/tinyxml2.cpp)
target_include_directories(tinyxml2 PUBLIC third_party/tinyxml2)

add_executable(csearch ${SOURCES})
target_include_directories(csearch PRIVATE include)
target_link_libraries(csearch PRIVATE miniz tinyxml2)
target_compile_definitions(csearch PRIVATE COLLECTIONSEARCH_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

find_program(PDFTOTEXT_EXECUTABLE NAMES pdftotext)
if(PDFTOTEXT_EXECUTABLE)
    file(TO_CMAKE_PATH "${PDFTOTEXT_EXECUTABLE}" PDFTOTEXT_CMAKE_PATH)
    target_compile_definitions(csearch PRIVATE COLLECTIONSEARCH_DEFAULT_PDFTOTEXT="${PDFTOTEXT_CMAKE_PATH}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(csearch_tests
            tests/SearchEngineTests.cpp
            src/Document.cpp
            src/Index.cpp
            src/Tokenizer.cpp
            src/DocumentExtractor.cpp
            src/SearchEngine.cpp
    )
    target_include_directories(csearch_tests PRIVATE include)
    target_link_libraries(csearch_tests PRIVATE miniz tinyxml2)
    target_compile_definitions(csearch_tests PRIVATE TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    if(MSVC)
        target_compile_options(csearch_tests PRIVATE /std:c++20 /utf-8)
    else()
        target_compile_options(csearch_tests PRIVATE -std=c++20)
    endif()
    add_test(NAME csearch_tests COMMAND csearch_tests)
    if(PDFTOTEXT_EXECUTABLE)
        add_test(NAME csearch_pdf_tests COMMAND csearch_tests --pdf)
        set_tests_properties(csearch_pdf_tests PROPERTIES
                ENVIRONMENT "COLLECTIONSEARCH_PDFTOTEXT=${PDFTOTEXT_EXECUTABLE}")
    endif()
endif()

if(MSVC)
    target_compile_options(csearch PRIVATE /std:c++20 /utf-8)
else()
    target_compile_options(csearch PRIVATE -std=c++20)
endif()

