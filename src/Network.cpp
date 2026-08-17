#include <Network.hpp>
#include <netlink/route/addr.h>
#include <netlink/route/route.h>
#include <arpa/inet.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>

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
    rtnl_link_set_name(link, "veth_h");
    rtnl_link_set_type(link, "veth");

    peer = rtnl_link_veth_get_peer(link);
    rtnl_link_set_name(peer, "veth_c");

    rtnl_link_set_ns_pid(peer, child_pid);

    int err = rtnl_link_add(sock_, link, NLM_F_CREATE);

    rtnl_link_put(peer);
    rtnl_link_put(link);

    if (err < 0){
        std::cerr << "Error" << nl_geterror(err) << std::endl;
        throw std::runtime_error("Link add failed"); 
    }
}

void NetworkManager::setInterfaceUP(const std::string& ifname) {
    struct rtnl_link *original_link = nullptr;
    struct rtnl_link *change_link = nullptr;
    int err;
    
    err = rtnl_link_get_kernel(sock_, 0, ifname.c_str(), &original_link);
    if (err < 0) {
        throw std::runtime_error("Failed to find interface " + ifname + 
                                 ": " + nl_geterror(err));
    }
    
    change_link = rtnl_link_alloc();
    if (!change_link) {
        rtnl_link_put(original_link);
        throw std::runtime_error("Failed to allocate change link");
    }
    
    rtnl_link_set_flags(change_link, IFF_UP);
    
    err = rtnl_link_change(sock_, original_link, change_link, 0);
    
    rtnl_link_put(original_link);
    rtnl_link_put(change_link);
    
    if (err < 0) {
        throw std::runtime_error("Failed to set UP " + ifname + ": " + nl_geterror(err));
    }
}

void NetworkManager::assignIP(const std::string& ifname, const std::string& ip_mask){
    struct rtnl_addr* addr = rtnl_addr_alloc();
    struct nl_addr* local = nullptr;
    struct rtnl_link* link = nullptr;

    int err = rtnl_link_get_kernel(sock_, 0, ifname.c_str(), &link);
    if (err < 0) {throw std::runtime_error("Failed to get link from name and socket: " + ifname);}

    int if_index = rtnl_link_get_ifindex(link);
    rtnl_link_put(link);
    if (if_index == 0) {throw std::runtime_error("Interface not found for IP: " + ifname);}

    err = nl_addr_parse(ip_mask.c_str(), AF_INET, &local);
    if (err < 0) {
        rtnl_addr_put(addr);
        throw std::runtime_error("Invalid IP format: " + std::string(nl_geterror(err)));
    }

    rtnl_addr_set_local(addr, local);
    rtnl_addr_set_ifindex(addr, if_index);
    rtnl_addr_set_prefixlen(addr, 24);

    err = rtnl_addr_add(sock_, addr, 0);

    nl_addr_put(local);
    rtnl_addr_put(addr);
    
    if (err < 0) {
        throw std::runtime_error("Failed to assign IP: " + std::string(nl_geterror(err)));
    }

}

void NetworkManager::enableIpForward(bool enable){
    const std::string path = "/proc/sys/net/ipv4/ip_forward";
    std::ofstream file(path);

    if (!file.is_open()){
        throw std::runtime_error("Failed to open" + path);
    }

    file << (enable ? 1 : 0);

    if (file.fail()){
        throw std::runtime_error("Failed to write in file" + path);
    }

    file.close();
}

void NetworkManager::setDefualtGateway(const std::string& gateway_ip){
    struct rtnl_route* route = rtnl_route_alloc();
    struct nl_addr* gateway = nullptr;
    struct nl_addr* dst = nullptr;
    struct rtnl_link* link = nullptr;

    int err = rtnl_link_get_kernel(sock_, 0, "veth_c", &link);
    if (err < 0) {throw std::runtime_error("Failed to get link from name and socket: veth_с");}
    int if_index = rtnl_link_get_ifindex(link);


    nl_addr_parse(gateway_ip.c_str(), AF_INET, &gateway);
    nl_addr_parse("0.0.0.0/0", AF_INET, &dst);

    rtnl_route_set_scope(route, RT_SCOPE_UNIVERSE);
    rtnl_route_set_family(route, AF_INET);
    rtnl_route_set_dst(route, dst);
    
    struct rtnl_nexthop* nh = rtnl_route_nh_alloc();
    rtnl_route_nh_set_ifindex(nh, if_index);
    rtnl_route_nh_set_gateway(nh, gateway);

    rtnl_route_add_nexthop(route, nh);
    rtnl_route_add(sock_, route, NLM_F_CREATE);

    rtnl_link_put(link);
    nl_addr_put(gateway);
    nl_addr_put(dst);
    rtnl_route_put(route);
}

void NetworkManager::addDNS(){
    std::ofstream dns("etc/resolv.conf");
    dns << "nameserver 8.8.8.8";
    dns.close();
}

// enableIpForward() + assignIP()/setDefualtGateway() alone get the container
// an address and a route to the host, but without NAT on the host side
// nothing routes container traffic past veth_h out to the real network.
void NetworkManager::addMasquerade(const std::string& subnet){
    std::string cmd = "iptables -t nat -A POSTROUTING -s " + subnet + " -j MASQUERADE";
    if (system(cmd.c_str()) != 0){
        throw std::runtime_error("Failed to add MASQUERADE rule for " + subnet +
                                  " (is iptables installed and are we root?)");
    }
}

void NetworkManager::removeMasquerade(const std::string& subnet){
    // Called from container teardown, which must not throw - warn instead.
    std::string cmd = "iptables -t nat -D POSTROUTING -s " + subnet + " -j MASQUERADE";
    if (system(cmd.c_str()) != 0){
        std::cerr << "Warning: failed to remove MASQUERADE rule for " << subnet << std::endl;
    }
}