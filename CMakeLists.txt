cmake_minimum_required(VERSION 3.15)
project(ts_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Pybind11 and SQLite
find_package(pybind11 REQUIRED)
find_package(SQLite3 REQUIRED)

pybind11_add_module(ts_engine
    src/python/bindings.cpp
    src/cpp/aggregator.cpp
    src/cpp/storage_db.cpp
    src/cpp/engine.cpp
)

target_include_directories(ts_engine PRIVATE src/cpp)
target_link_libraries(ts_engine PRIVATE SQLite::SQLite3)

install(TARGETS ts_engine DESTINATION .)
