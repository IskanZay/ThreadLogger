#include <queue>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "WriteLog.h"
#include "ServerSocket.h"
using namespace std;

int main()
{
    WSADATA wsadata;
    if (WSAStartup(MAKEWORD(2, 2), &wsadata) != 0)
    {
        cerr << "Ошибка инициализации Winsock" << '\n';
        return 1;
    }

    string logPath;
    cout << "Введите путь: ";
    cin >> logPath;

    {
        ServerSocket master_socket("8080", "127.0.0.1", logPath);
        master_socket.run();
    }

    cin.get();

    WSACleanup();
    return 0;
}