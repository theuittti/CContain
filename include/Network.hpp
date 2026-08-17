#pragma once
#include <netlink/netlink.h>
#include <netlink/route/link.h>
#include <netlink/route/link/veth.h>
#include <string>
#include <net/if.h>


class NetworkManager
{
    public:
        NetworkManager();
        ~NetworkManager();

        void setupVeth(pid_t child_pid);
        void setInterfaceUP(const std::string& ifname);
        void assignIP(const std::string& ifname, const std::string& ip_mask);
        void static enableIpForward(bool enable);
        void setDefualtGateway(const std::string& gateway_ip);
        void static addDNS();
        void static addMasquerade(const std::string& subnet);
        void static removeMasquerade(const std::string& subnet);

    private:
        struct nl_sock* sock_;
};