#pragma once
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

class Addrinfo
{
private:
    addrinfo hints;
    addrinfo* result;
    string m_ip;
    string m_port;
    bool m_isServer;

public:
    Addrinfo(const std::string& ip, const std::string& port, bool isServer = false) : m_ip(ip), m_port(port), result(nullptr), m_isServer(isServer)
    {
        ZeroMemory(&hints, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;

        if (isServer) 
        {
            hints.ai_flags = AI_PASSIVE; 
        }

        const char* node = isServer ? nullptr : m_ip.c_str();
        int code = getaddrinfo(node, port.c_str(), &hints, &result);
        if (code != 0) 
        {
            throw runtime_error("getaddrinfo failed: " + to_string(code));
        }
    }

    ~Addrinfo()
    {
        if (result) 
        {
            freeaddrinfo(result);
            result = nullptr;
        }
    }

    addrinfo* getResult() const { return result; }

    Addrinfo(const Addrinfo&) = delete;
    Addrinfo& operator=(const Addrinfo&) = delete;
};