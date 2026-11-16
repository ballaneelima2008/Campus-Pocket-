
cmake_minimum_required(VERSION 3.16)
project(CampusPocket VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)

add_library(campuspocket_core
    src/money.cpp
    src/transaction.cpp
    src/budget.cpp
    src/database.cpp
)

target_include_directories(campuspocket_core PUBLIC include)
target_link_libraries(campuspocket_core PUBLIC SQLite::SQLite3)
target_compile_options(campuspocket_core PRIVATE -Wall -Wextra -Wpedantic)

# Existing command-line application
add_executable(campuspocket src/main.cpp)
target_link_libraries(campuspocket PRIVATE campuspocket_core)

# HTTP API for the React frontend
add_executable(campuspocket_api src/api.cpp)
target_include_directories(campuspocket_api PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cpp-httplib"
)
target_link_libraries(campuspocket_api PRIVATE
    campuspocket_core
    Threads::Threads
)
target_compile_definitions(campuspocket_api PRIVATE CPPHTTPLIB_NO_SSL)

# Existing automated tests
enable_testing()
add_executable(campuspocket_tests tests/test_core.cpp)
target_link_libraries(campuspocket_tests PRIVATE campuspocket_core)
add_test(NAME campuspocket_tests COMMAND campuspocket_tests)
