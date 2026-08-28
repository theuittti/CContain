#include <Commands.hpp>
#include <Args.hpp>
#include <Container.hpp>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

using CommandFn = std::function<int(int, char**)>;

int cmdRun(int argc, char* argv[]){
    ContainerConfig config;
    if (!parseArgs(argc, argv, config)){
        return 1;
    }

    try {
        Container container(config);
        container.start();
        container.wait();
    }
    catch (const std::exception& e){
        std::cerr << e.what() << std::endl;
        return 1;
    }
    return 0;
}

// New subcommands (list/stop/exec/...) register here - each is just a
// function over its own argv, nothing else in the CLI needs to change.
const std::map<std::string, CommandFn>& commands(){
    static const std::map<std::string, CommandFn> table = {
        {"run", cmdRun},
    };
    return table;
}

void printTopLevelUsage(const char* prog){
    std::cerr << "Usage: sudo " << prog << " <command> [args...]\n\n"
              << "Commands:\n"
              << "  run <rootfs_path> <storage_path> [memory_limit_bytes]"
                 "   Create and start a container\n";
}

}

int runCli(int argc, char* argv[]){
    if (argc < 2){
        printTopLevelUsage(argv[0]);
        return 1;
    }

    const std::string command = argv[1];
    const auto& table = commands();
    auto it = table.find(command);
    if (it == table.end()){
        std::cerr << "Unknown command: " << command << "\n\n";
        printTopLevelUsage(argv[0]);
        return 1;
    }

    // The subcommand gets its own argv[0] ("<prog> <command>", for its own
    // usage messages) followed by whatever came after the command name.
    const std::string subProgName = std::string(argv[0]) + " " + command;
    std::vector<char*> subArgv;
    subArgv.push_back(const_cast<char*>(subProgName.c_str()));
    for (int i = 2; i < argc; ++i){
        subArgv.push_back(argv[i]);
    }

    return it->second(static_cast<int>(subArgv.size()), subArgv.data());
}
