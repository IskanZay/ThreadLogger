#pragma once
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "Addrinfo.h"
using namespace std;

class Socket
{
protected:
    SOCKET m_socket;
    string m_ip;
    string m_port;
    bool m_isConnected;

public:
    Socket() : m_socket(INVALID_SOCKET), m_isConnected(false) {}

    virtual ~Socket()
    {
        if (m_socket != INVALID_SOCKET)
        {
            closesocket(m_socket);
            m_socket = INVALID_SOCKET;
        }
    }

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    bool isValid() const { return m_socket != INVALID_SOCKET; }

    virtual bool sendMessage(const string& message)
    {
        if (!m_isConnected || m_socket == INVALID_SOCKET)
        {
            cerr << "Сокет не подключён" << endl;
            return false;
        }

        int total_sent = 0;
        int message_len = static_cast<int>(message.length());

        while (total_sent < message_len)
        {
            int sent = send(m_socket, message.c_str() + total_sent, message_len - total_sent, 0);

            if (sent == SOCKET_ERROR)
            {
                cerr << "Ошибка отправки: " << WSAGetLastError() << endl;
                return false;
            }

            total_sent += sent;
        }

        cout << "Отправлено: " << total_sent << " байт" << endl;
        return true;
    }

    virtual string receiveMessage(int bufferSize = 4096)
    {
        if (!m_isConnected || m_socket == INVALID_SOCKET)
        {
            return "";
        }

        char* buffer = new char[bufferSize];
        int bytes = recv(m_socket, buffer, bufferSize - 1, 0);

        if (bytes > 0)
        {
            buffer[bytes] = '\0';
            string result(buffer);
            delete[] buffer;
            return result;
        }
        else if (bytes == 0)
        {
            m_isConnected = false;
            closesocket(m_socket);
            m_socket = INVALID_SOCKET;
        }
        else
        {
            cerr << "Ошибка получения: " << WSAGetLastError() << endl;
        }

        delete[] buffer;
        return "";
    }

    SOCKET getSocket() const { return m_socket; }
};