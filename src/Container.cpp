#include <Container.hpp>
#include <Network.hpp>
#include <iostream>
#include <sched.h>   
#include <sys/wait.h> 
#include <unistd.h>   
#include <vector>     
#include <cstring>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <filesystem>
#include <fstream>
#include <ctime>

namespace {
    // Combines wall-clock time with the host PID so two containers started
    // within the same second (e.g. concurrent invocations of CContain) get
    // distinct session/storage directories instead of colliding.
    std::string makeSessionId(std::time_t now, pid_t pid){
        return std::to_string(now) + "-" + std::to_string(pid);
    }

    // Must match the veth_h/veth_c addresses assigned below.
    const std::string kContainerSubnet = "10.0.0.0/24";

    // Zero functional value. "Контейнер уничтожен." on teardown deserved a
    // counterpart on the way up.
    void printBanner(){
        std::cout <<
R"(   ____ ____            _        _
  / ___/ ___|___  _ __ | |_ __ _(_)_ __
 | |  | |   / _ \| '_ \| __/ _` | | '_ \
 | |__| |__| (_) | | | | || (_| | | | | |
  \____\____\___/|_| |_|\__\__,_|_|_| |_|
)" << "        контейнер оживает...\n" << std::endl;
    }
}

Container::Container(const ContainerConfig& config){
    config_ = config;
    stack_.resize(1024*1024);
    session_id_ = makeSessionId(std::time(nullptr), getpid());

}

Container::~Container() {
    clear_overlay();
    clear_cgroups();
    clear_network();
    std::cout << "Контейнер уничтожен." << std::endl;
}

void Container::start() {
    printBanner();

    void* stack_top = stack_.data() + stack_.size();
    child_pid = clone(runner, stack_top, CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWPID | SIGCHLD | CLONE_NEWNET, this);

    if (child_pid == -1) {
        throw std::runtime_error("Failed to clone: " + std::string(strerror(errno)));
    }

    std::cout << "Child PID - " << child_pid << std::endl;

    NetworkManager net;
    net.setupVeth(child_pid);
    net.setInterfaceUP("veth_h");
    net.assignIP("veth_h", "10.0.0.1/24");

    // Without host-side forwarding + NAT, the container has an address and a
    // route to the host but nothing routes its traffic past veth_h to the
    // real network - it can reach the host, not the internet.
    NetworkManager::enableIpForward(true);
    NetworkManager::addMasquerade(kContainerSubnet);

    if (config_.memory_limit > 0){
        setup_cgroups(child_pid);
    }
}

int Container::runner(void *args){
    auto self = static_cast<Container*>(args);
    self->setup();
    return 0;
}

void Container::wait() {
    if (child_pid != -1) {
        waitpid(child_pid, nullptr, 0);
    }
}

void Container::setup_cgroups(pid_t pid)
{
    std::string path = "/sys/fs/cgroup/CContain";
    std::cout << path;
    try {
        std::filesystem::create_directories(path);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to create cgroup dir: " + std::string(e.what()));
    }

    std::ofstream procs(path + "/cgroup.procs");
    std::ofstream mem_max(path + "/memory.max");

    if (!procs.is_open() || !mem_max.is_open()) {
        throw std::runtime_error("Failed to open cgroup files. Are you root?");
    }

    procs << pid << std::endl;
    mem_max << config_.memory_limit << std::endl;

    if (procs.fail() || mem_max.fail()) {
        throw std::runtime_error("Failed to write to cgroup files");
    }
}

void Container::clear_cgroups(){
    // Called from the (implicitly noexcept) destructor, so failures must be
    // reported, not thrown — a throwing removal here would call std::terminate.
    std::error_code ec;
    const std::string path = "/sys/fs/cgroup/CContain";
    if (std::filesystem::exists(path, ec)){
        std::filesystem::remove(path, ec);
        if (ec){
            std::cerr << "Warning: failed to remove cgroup " << path << ": " << ec.message() << std::endl;
        }
    }
}

void Container::setup(){
    sethostname(config_.hostname.c_str(), config_.hostname.size());
    mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL);

    mount_overlay();

    chdir((config_.storage_path / ("session" + session_id_ + "/merged")).c_str());
    mkdir(".oldroot", 0777);

    NetworkManager::addDNS();

    if (syscall(SYS_pivot_root, ".", ".oldroot") == -1) {
        perror("pivot_root");
    }
    
    chdir("/");
    mount("proc", "/proc", "proc", 0, NULL);

    umount2("/.oldroot", MNT_DETACH);
    rmdir("/.oldroot");

    usleep(100000);
    system("ip link show");

    try {
        NetworkManager child_net; 
        child_net.setInterfaceUP("veth_c");
        child_net.setInterfaceUP("lo");
        child_net.assignIP("veth_c", "10.0.0.2/24");
        child_net.setDefualtGateway("10.0.0.1");
        std::cout << "Interfaces are UP!" << std::endl;
    }
    catch (const std::exception& e) {
        std::cerr << "Net error: " << e.what() << std::endl;
    }

    char* shell_args[] = { (char*)"/bin/sh", NULL };
    execvp(shell_args[0], shell_args);

    perror("execvp failed");
}

void Container::mount_overlay(){

    std::filesystem::path session_path = config_.storage_path / ("session" + session_id_);

    std::filesystem::create_directories(session_path / "upper");
    std::filesystem::create_directories(session_path / "work");
    std::filesystem::create_directories(session_path / "merged");

    std::string opt = "lowerdir=" + config_.rootfs_path.string() + 
                      ",upperdir=" + (session_path / "upper").string() + 
                      ",workdir=" + (session_path / "work").string();

    if (mount("overlay", (session_path.string() + "/merged").c_str(), "overlay", 0, opt.c_str()) == -1){
        throw std::runtime_error("Failed to mount overlay");
    }

}

void Container::clear_overlay(){
    // Same reasoning as clear_cgroups(): never throw out of the destructor path.
    std::error_code ec;
    std::filesystem::remove_all(config_.storage_path / ("session" + session_id_), ec);
    if (ec){
        std::cerr << "Warning: failed to remove overlay session dir: " << ec.message() << std::endl;
    }
}

void Container::clear_network(){
    // removeMasquerade() itself never throws - safe to call unconditionally
    // from the destructor path.
    NetworkManager::removeMasquerade(kContainerSubnet);
}