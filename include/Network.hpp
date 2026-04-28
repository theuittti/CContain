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

    private:
        struct nl_sock* sock_;
};