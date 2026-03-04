 #include <Container.hpp>
 #include <iostream>

 int main(int argc, char* argv[]){
    if (argc < 2) {
        std::cerr << "Использование: sudo " << argv[0] << " <путь_к_rootfs>" << std::endl;
        return 1;
    }
    try
    {
        ContainerConfig config;
        config.hostname = "new-container";
        config.rootfs_path = argv[1];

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