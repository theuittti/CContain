#include <Args.hpp>
#include <iostream>

bool parseArgs(int argc, char* argv[], ContainerConfig& config){
    if (argc < 3){
        std::cerr << "Usage: sudo " << argv[0]
                   << " <rootfs_path> <storage_path> [memory_limit_bytes]" << std::endl;
        return false;
    }

    config.hostname = "new-container";
    config.rootfs_path = argv[1];
    config.storage_path = argv[2];
    config.memory_limit = -1;

    if (argc >= 4){
        try {
            config.memory_limit = std::stoll(argv[3]);
        }
        catch (const std::invalid_argument&){
            std::cerr << "Memory limit must be a number" << std::endl;
            return false;
        }
        catch (const std::out_of_range&){
            std::cerr << "Memory limit value is too large" << std::endl;
            return false;
        }

        if (config.memory_limit <= 0){
            std::cerr << "Memory limit must be a positive number of bytes" << std::endl;
            return false;
        }
    }

    return true;
}
