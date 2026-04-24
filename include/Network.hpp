#pragma once
#include <netlink/netlink.h>
#include <netlink/route/link.h>
#include <netlink/route/link/veth.h>
#include <string>


class NetworkManager
{
    public:
        NetworkManager();
        ~NetworkManager();

        void setupVeth(pid_t child_pid);

    private:
        struct nl_sock* sock_; //синтаксис Си, чтоб я не забыл 
};