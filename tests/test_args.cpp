#include <Args.hpp>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

// Small argv builder: keeps the char* array's storage alive for the call.
struct FakeArgv {
    std::vector<std::string> storage;
    std::vector<char*> argv;

    explicit FakeArgv(std::initializer_list<const char*> args) : storage(args.begin(), args.end()) {
        for (auto& s : storage) argv.push_back(s.data());
    }
    int argc() const { return static_cast<int>(argv.size()); }
    char** data() { return argv.data(); }
};

int main(){
    {
        FakeArgv args{"CContain"};
        ContainerConfig config;
        assert(parseArgs(args.argc(), args.data(), config) == false);
    }
    {
        FakeArgv args{"CContain", "/tmp/rootfs", "/tmp/storage"};
        ContainerConfig config;
        assert(parseArgs(args.argc(), args.data(), config) == true);
        assert(config.rootfs_path == "/tmp/rootfs");
        assert(config.storage_path == "/tmp/storage");
        assert(config.memory_limit == -1);
    }
    {
        FakeArgv args{"CContain", "/tmp/rootfs", "/tmp/storage", "1048576"};
        ContainerConfig config;
        assert(parseArgs(args.argc(), args.data(), config) == true);
        assert(config.memory_limit == 1048576);
    }
    {
        FakeArgv args{"CContain", "/tmp/rootfs", "/tmp/storage", "not_a_number"};
        ContainerConfig config;
        assert(parseArgs(args.argc(), args.data(), config) == false);
    }
    {
        FakeArgv args{"CContain", "/tmp/rootfs", "/tmp/storage", "0"};
        ContainerConfig config;
        assert(parseArgs(args.argc(), args.data(), config) == false);
    }

    std::cout << "All parseArgs tests passed!" << std::endl;
    return 0;
}
