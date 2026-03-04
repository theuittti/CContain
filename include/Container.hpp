#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <sys/types.h>

struct ContainerConfig
{
    std::string hostname;
    std::filesystem::path rootfs_path;
};

class Container
{
private:
    ContainerConfig config_;
    std::vector<char> stack_;
    pid_t child_pid = -1;

    static int runner(void* args);
    void setup();
    
public:
    Container(const ContainerConfig& config);
    void start();
    void wait();
    ~Container();
};


