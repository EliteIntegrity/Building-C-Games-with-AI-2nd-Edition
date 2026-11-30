# Builds the content check twice: check_old with the content sources from
# before the change (copied into old/), and check_new with those in src/.
cmake_minimum_required(VERSION 3.25)
project(ContentCheck LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(/W4 /utf-8)

get_filename_component(PILOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

file(GLOB RULES_SOURCES "${PILOT}/src/rules/*.cpp")
add_library(rules STATIC ${RULES_SOURCES})
target_include_directories(rules PUBLIC "${PILOT}/src")

add_library(json INTERFACE)
target_include_directories(json SYSTEM INTERFACE "${PILOT}/third_party")

file(GLOB OLD_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/old/src/content/*.cpp")
add_executable(check_old harness.cpp ${OLD_SOURCES})
target_include_directories(check_old BEFORE PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/old/src")
target_link_libraries(check_old PRIVATE rules json)

file(GLOB NEW_SOURCES CONFIGURE_DEPENDS "${PILOT}/src/content/*.cpp")
add_executable(check_new harness.cpp ${NEW_SOURCES})
target_link_libraries(check_new PRIVATE rules json)
