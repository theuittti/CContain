 #include <Container.hpp>
 #include <iostream>

 int main(int argc, char* argv[]){
    if (argc < 3) {
        std::cerr << "Usage: sudo " << argv[0] << " <rootfs_path> <storage_path> <memory_limit_bytes>" << std::endl;
        return 1;
    }
    try
    {
        ContainerConfig config;
        config.hostname = "new-container";
        config.rootfs_path = argv[1];
        config.storage_path = argv[2];

        if (argc >= 4){
            try {
                config.memory_limit = std::stoll(argv[3]);
            } 
            catch (const std::invalid_argument& e){
                std::cerr << "Memory limit must be a number";
            }
            catch (const std::out_of_range& e){
                std::cerr << "Memory limit value is too large";
            }
        }
        else {config.memory_limit = -1;}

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