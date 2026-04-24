#include <Network.hpp>
#include <iostream>

NetworkManager::NetworkManager(){
    sock_ = nl_socket_alloc();
    if (nl_connect(sock_, NETLINK_ROUTE) < 0){
        throw std::runtime_error("Unable to connect");
    }
}

NetworkManager::~NetworkManager(){
    if (sock_){
        nl_socket_free(sock_);
    }
}

void NetworkManager::setupVeth(pid_t child_pid){
    struct rtnl_link * link = nullptr;
    struct rtnl_link* peer = nullptr;
    
    link = rtnl_link_alloc();
    rtnl_link_set_name(link, "veth_h"); //host
    rtnl_link_set_type(link, "veth");\

    peer = rtnl_link_veth_get_peer(link);
    rtnl_link_set_name(peer, "veth_c"); //container

    rtnl_link_set_ns_pid(peer, child_pid);

    int err = rtnl_link_add(sock_, link, NLM_F_CREATE);

    if (err < 0){
        std::cerr << "Error" << nl_geterror(err) << std::endl;
        rtnl_link_put(link);
        throw std::runtime_error("Link add failed"); 
    }

    rtnl_link_put(link);    

}
