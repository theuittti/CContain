cmake_minimum_required(VERSION 3.10)

project(CContain)              

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(include)

add_executable(CContain
 src/main.cpp
 src/Container.cpp)