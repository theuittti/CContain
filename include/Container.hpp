#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <sys/types.h>

struct ContainerConfig
{
    std::string hostname;
    std::filesystem::path rootfs_path;
    long int memory_limit = -1;
};

class Container
{
private:
    ContainerConfig config_;
    std::vector<char> stack_;
    pid_t child_pid = -1;

    static int runner(void* args);
    void setup();
    void setup_cgroups(pid_t pid);
    void clear_cgroups();
    
public:
    Container(const ContainerConfig& config);
    void start();
    void wait();
    ~Container();
};


