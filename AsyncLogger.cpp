#include <queue>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include "WriteLog.h"
using namespace std;

int main()
{
    WriteLog wrt("out.txt");

    wrt.startWriteThread();
    thread writer(&WriteLog::WriteThread, &wrt);

    thread client1(&WriteLog::Log, &wrt, "message1");
    thread client2(&WriteLog::Log, &wrt, "message2");
    thread client3(&WriteLog::Log, &wrt, "message3");
    thread client4(&WriteLog::Log, &wrt, "message4");


    client1.join();
    client2.join();
    client3.join();
    client4.join();

    wrt.stopWriteThread();
    writer.join();
}

