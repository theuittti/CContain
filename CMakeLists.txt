cmake_minimum_required(VERSION 3.10)

project(CContain)              

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(include)

add_executable(CContain
    src/main.cpp
    src/Args.cpp
    src/Container.cpp
    src/Network.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBNL3 REQUIRED libnl-3.0 libnl-route-3.0)

include_directories(${LIBNL3_INCLUDE_DIRS})
target_link_libraries(CContain ${LIBNL3_LIBRARIES})  # ← ИСПРАВЛЕНО

# --- Tests ---
# parseArgs() has no namespace/root dependency, so it's covered by a plain
# unit test that runs without privileges (unlike the rest of the project).
enable_testing()
add_executable(test_args tests/test_args.cpp src/Args.cpp)
add_test(NAME test_args COMMAND test_args)