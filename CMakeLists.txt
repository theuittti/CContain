cmake_minimum_required(VERSION 3.10)

project(CContain)              

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(include)

add_executable(CContain
    src/main.cpp
    src/Commands.cpp
    src/Args.cpp
    src/Container.cpp
    src/Network.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBNL3 REQUIRED libnl-3.0 libnl-route-3.0)

include_directories(${LIBNL3_INCLUDE_DIRS})
target_link_libraries(CContain ${LIBNL3_LIBRARIES})  # ← ИСПРАВЛЕНО

# --- Tests ---
enable_testing()

# parseArgs() has no namespace/root dependency, so it's covered by a plain
# unit test that runs without privileges (unlike the rest of the project).
add_executable(test_args tests/test_args.cpp src/Args.cpp)
add_test(NAME test_args COMMAND test_args)

# Only runCli()'s failure paths (no/unknown/incomplete subcommand) are
# exercised - they all return before touching namespaces, so this also
# needs no privileges. It still links Container.cpp/Network.cpp because
# cmdRun() references them, hence the same libnl3 dependency as CContain.
add_executable(test_cli tests/test_cli.cpp src/Commands.cpp src/Args.cpp src/Container.cpp src/Network.cpp)
target_link_libraries(test_cli ${LIBNL3_LIBRARIES})
add_test(NAME test_cli COMMAND test_cli)