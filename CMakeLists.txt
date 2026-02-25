cmake_minimum_required(VERSION 4.0)

project(asap2_address_updater LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_DEBUG_POSTFIX ".d")

set(LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)

add_executable(${PROJECT_NAME} WIN32)

target_compile_definitions(${PROJECT_NAME} PRIVATE UNICODE)

target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

file(GLOB SOURCES_H CONFIGURE_DEPENDS "*.h")
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} SOURCES_CPP)
file(GLOB SOURCES_RC CONFIGURE_DEPENDS "*.rc")
target_sources(${PROJECT_NAME}
    PRIVATE
        ${SOURCES_H}
        ${SOURCES_CPP}
        ${SOURCES_RC}
        ${CMAKE_CURRENT_SOURCE_DIR}/asap2_address_updater.manifest
)
