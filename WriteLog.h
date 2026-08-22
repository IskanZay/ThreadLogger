#pragma once
#include <queue>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include <memory>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

class WriteLog
{
private:
    queue<string> m_data_queue;
    string m_filename;
    bool running = false;
    ofstream fout;

    thread m_thread;
    mutex mtx;
    condition_variable cv;

public:
    WriteLog(string filename)
    {
        fs::path path(filename);

        if (path.is_absolute())
        {
            m_filename = filename;
        }
        else
        {
            m_filename = (fs::current_path() / path).string();
        }

        fs::create_directories(fs::path(m_filename).parent_path());

        fout.open(m_filename, ios::app);
        if (!fout.is_open())
        {
            cerr << "ошибка открытия файла: " << m_filename << '\n';
        }
        else
        {
            fout << "Начало лога:" << '\n';
            fout.flush();
        }
    }

    ~WriteLog()
    {
        stopWriteThread();

        {
            lock_guard<mutex> lock(mtx);
            while (!m_data_queue.empty())
            {
                if (fout.is_open())
                {
                    fout << m_data_queue.front() << '\n';
                    fout.flush();
                    cout << m_data_queue.front() << '\n';
                }
                m_data_queue.pop();
            }
        }

        if (fout.is_open())
        {
            fout << "Конец лога" << '\n';
            fout.flush();
            fout.close();
        }
    }

    void Log(string message)
    {
        {
            unique_lock<mutex> lock(mtx);
            if (!running)
            {
                return;
            }
            m_data_queue.push(message);
        }
        cv.notify_one();
    }

    void WriteThread()
    {
        while (true)
        {
            unique_lock<mutex> lock(mtx);
            cv.wait(lock, [this]() { return !m_data_queue.empty() || !running; });

            if (!running && m_data_queue.empty())
            {
                break;
            }

            vector<string> vc;
            while (!m_data_queue.empty())
            {
                vc.push_back(m_data_queue.front());
                m_data_queue.pop();
            }

            lock.unlock();

            if (fout.is_open())
            {
                for (const string& msg : vc)
                {
                    fout << msg << '\n';
                    fout.flush();
                }
                fout.flush();
            }
            else
            {
                cout << "Файл не открыт" << endl;
            }
        }
    }

    void startWriteThread()
    {
        running = true;
        m_thread = thread(&WriteLog::WriteThread, this);
    }

    void stopWriteThread()
    {
        {
            lock_guard<mutex> lock(mtx);
            running = false;
        }
        cv.notify_all();

        if (m_thread.joinable())
        {
            m_thread.join();
        }
    }

    void printFileContent()
    {
        ifstream file(m_filename);
        if (file.is_open())
        {
            string line;
            int lineNum = 0;
            while (getline(file, line))
            {
                cout << ++lineNum << ": " << line << endl;
            }
            file.close();
        }
        else
        {
            cout << ": " << m_filename << '\n';
        }
    }
};