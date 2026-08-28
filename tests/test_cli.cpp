#include <Commands.hpp>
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

// Only the failure paths are exercised here: they all return before
// Container::start() ever touches namespaces/cgroups, so this runs fine
// without root. A successful "run" is out of scope for a unit test.
int main(){
    {
        // No subcommand at all.
        FakeArgv args{"CContain"};
        assert(runCli(args.argc(), args.data()) == 1);
    }
    {
        // Unknown subcommand.
        FakeArgv args{"CContain", "frobnicate"};
        assert(runCli(args.argc(), args.data()) == 1);
    }
    {
        // Known subcommand, but missing its required arguments -
        // parseArgs() should reject this before any Container is built.
        FakeArgv args{"CContain", "run"};
        assert(runCli(args.argc(), args.data()) == 1);
    }

    std::cout << "All runCli tests passed!" << std::endl;
    return 0;
}
