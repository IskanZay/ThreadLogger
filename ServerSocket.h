#pragma once

#include <memory>
#include <vector>
#include <unordered_map>

#include "Socket.h"
#include "WriteLog.h"

class ServerSocket : public Socket
{
private:
    vector<WSAPOLLFD> m_wsafd;
    vector<SOCKET> m_clients;
    unordered_map<SOCKET, string> m_read_buffers;
    shared_ptr<WriteLog> m_logger;
    bool m_running = true;

public:
    ServerSocket(const string& port, const string& ip = "", const string& logPath = "server.txt")
        : m_logger(make_shared<WriteLog>(logPath))  
    {
        m_logger->startWriteThread();

        try
        {
            Addrinfo addrinfo(ip, port, true);
            m_socket = createAndBind(addrinfo);

            if (m_socket != INVALID_SOCKET)
            {
                m_ip = ip.empty() ? "0.0.0.0" : ip;
                m_port = port;
                m_isConnected = true;

                u_long mode = 1;
                ioctlsocket(m_socket, FIONBIO, &mode);

                if (listen(m_socket, SOMAXCONN) == SOCKET_ERROR)
                {
                    throw runtime_error("Ошибка прослушивания сокета");
                }

                WSAPOLLFD fd;
                fd.fd = m_socket;
                fd.events = POLLRDNORM;
                fd.revents = 0;
                m_wsafd.push_back(fd);

                string msg = "Сервер запущен нп айпи и порту: " + m_ip + ":" + m_port;
                cout << msg << '\n';
                m_logger->Log(msg);
            }
        }
        catch (const exception& e)
        {
            cerr << "Ошибка: " << e.what() << '\n';
            m_socket = INVALID_SOCKET;
            m_isConnected = false;
        }
    }

    void stop() { m_running = false; }

	SOCKET createAndBind(Addrinfo& addrinfo)
	{
        SOCKET sock = INVALID_SOCKET;

        for (::addrinfo* ptr = addrinfo.getResult(); ptr != nullptr; ptr = ptr->ai_next)
        {
            sock = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
            if (sock == INVALID_SOCKET)
            {
                continue;
            }

            int reuse = 1;
            setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&reuse), sizeof(reuse));

            if (bind(sock, ptr->ai_addr, static_cast<int>(ptr->ai_addrlen)) == SOCKET_ERROR)
            {
                closesocket(sock);
                sock = INVALID_SOCKET;
                throw runtime_error("Ошибка привязки к сокету");
            }

            break;
        }

        return sock;
	}

    void acceptClient() 
    {
        SOCKET client = accept(m_socket, nullptr, nullptr);
        if (client != INVALID_SOCKET) 
        {
            u_long mode = 1;
            ioctlsocket(client, FIONBIO, &mode);

            m_clients.push_back(client);

            WSAPOLLFD fd;
            fd.fd = client;
            fd.events = POLLRDNORM;
            fd.revents = 0;
            m_wsafd.push_back(fd);

            string msg = "Новый клиент подключился. Всего клиентов: " + to_string(m_clients.size());
            cout << msg << '\n';
            m_logger->Log(msg);
        }
    }

    const vector<SOCKET>& getClients() const { return m_clients; }

    void handleRead(SOCKET sock)
    {
        char buffer[4096];
        int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);

        if (bytes > 0)
        {
            buffer[bytes] = '\0';

            m_read_buffers[sock] += buffer;

            string logMsg = "Полчуенные данные : " + to_string(sock) + ": " + buffer;
            m_logger->Log(logMsg);

            processMessages(sock);
        }
        else if (bytes == 0)
        {
            string msg = "Клиент " + to_string(sock) + " отключился";
            cout << msg << '\n';
            m_logger->Log(msg);
            removeClient(sock);
        }
        else
        {
            int error = WSAGetLastError();
            if (error != WSAEWOULDBLOCK)
            {
                removeClient(sock);
            }
        }
    }

    void processMessages(SOCKET sock)
    {
        string& buffer = m_read_buffers[sock];
        size_t pos;

        while ((pos = buffer.find('\n')) != string::npos)
        {
            string message = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);

            string response = "Эхо сообщение: " + message + "\n";
            send(sock, response.c_str(), response.length(), 0);

            m_logger->Log("Ответ " + to_string(sock) + ": " + message);
        }

        if (buffer.size() > 1024 * 1024) 
        {
            m_logger->Log("Ошибка переполнения буфера");
            removeClient(sock);
        }
    }

    void removeClient(SOCKET sock)
    {
        auto it = find(m_clients.begin(), m_clients.end(), sock);
        if (it != m_clients.end())
        {
            m_clients.erase(it);
        }

        auto wsIt = find_if(m_wsafd.begin(), m_wsafd.end(), [sock](const WSAPOLLFD& fd) { return fd.fd == sock; });
        if (wsIt != m_wsafd.end())
        {
            m_wsafd.erase(wsIt);
        }

        m_read_buffers.erase(sock);

        closesocket(sock);

        string msg = "Клиент " + to_string(sock) + " удалён. Осталось: " + to_string(m_clients.size());
        cout << msg << '\n';
        m_logger->Log(msg);
    }

    void run()
    {
        if (m_socket == INVALID_SOCKET)
        {
            m_logger->Log("Ошибка");
            return;
        }

        cout << "Сервер запущен. Сервер ждёт подключений" << '\n';
        m_logger->Log("Сервер запущен");

        while (m_running)
        {
            int result = WSAPoll(m_wsafd.data(),
                static_cast<ULONG>(m_wsafd.size()),
                1000);

            if (result == SOCKET_ERROR)
            {
                m_logger->Log("Ошибка");
                m_logger->stopWriteThread();
                break;
            }

            if (result == 0)
            {
                continue;
            }

            for (size_t i = 0; i < m_wsafd.size(); i++)
            {
                if (m_wsafd[i].revents == 0) continue;

                SOCKET sock = m_wsafd[i].fd;
                short revents = m_wsafd[i].revents;

                if (revents & (POLLERR | POLLHUP | POLLNVAL))
                {
                    string msg = "Ошибка сокета: " + to_string(sock);
                    cout << msg << '\n';
                    m_logger->Log("Ошибка: " + msg);
                    if (sock != m_socket)
                    {
                        removeClient(sock);
                    }
                    continue;
                }


                if (sock == m_socket && (revents & POLLRDNORM))
                {
                    acceptClient();
                }
                else if (revents & POLLRDNORM)
                {
                    handleRead(sock);
                }
            }
        }
    }

    ~ServerSocket()
    {
        m_logger->Log("Сервер выключен");

        for (SOCKET s : m_clients)
        {
            closesocket(s);
        }
        m_clients.clear();
        m_read_buffers.clear();
        m_wsafd.clear();

        m_logger->stopWriteThread();
    }
};

