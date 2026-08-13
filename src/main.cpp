 #include <Container.hpp>
 #include <Args.hpp>
 #include <iostream>

 int main(int argc, char* argv[]){
    ContainerConfig config;
    if (!parseArgs(argc, argv, config)){
        return 1;
    }

    try
    {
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
