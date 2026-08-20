#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "Socket.h"
#include <iostream>

#pragma comment(lib, "ws2_32.lib")

class Polling
{
private:
	Socket listen_sock;
	WSAPOLLFD wsapoll;

public:
	Polling(const string& ip, const string& port) : listen_sock()
	{

	}
};

