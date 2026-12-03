cmake_minimum_required(VERSION 3.15)
project(WarehouseStockOrderChecker LANGUAGES CXX)

add_executable(warehouse_checker
    src/main.cpp
    src/Warehouse.cpp
)
target_include_directories(warehouse_checker PRIVATE include)
target_compile_features(warehouse_checker PRIVATE cxx_std_17)
if(MINGW)
    target_link_options(warehouse_checker PRIVATE -static)
endif()
