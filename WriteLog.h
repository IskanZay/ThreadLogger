#pragma once
#include <queue>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include <memory>
#include <fstream>
using namespace std;

class WriteLog
{
private:
	queue<string> m_data_queue;
	string m_filename;
	bool running = false;
	ofstream fout;

	mutex mtx;
	condition_variable cv;

public:
	WriteLog(string filename) : m_filename(filename), fout(m_filename) 
	{
		fout.open(m_filename, ios::app);
		if (!fout.is_open()) 
		{
			cerr << "Ошибка открытия файла" << m_filename << '\n';
		}
	}

	~WriteLog()
	{
		stopWriteThread();
		if (fout.is_open()) 
		{
			fout.close();
		}
	}
	
	void Log(string message)
	{
		{
			unique_lock<mutex> lock(mtx);
			if (!running) return;
			m_data_queue.push(message);
			cv.notify_one();
		}
	}

	void WriteThread()
	{
		while (true)
		{
			unique_lock<mutex> lock(mtx);

			cv.wait(lock, [this]() {return !m_data_queue.empty() || !running; });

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

			if (fout.is_open()) 
			{
				for (const string& msg : vc)
				{
					fout << msg << '\n';
				}
				fout.flush(); 
			}
		}
	}

	void startWriteThread()
	{
		running = true;
	}

	void stopWriteThread()
	{
		{
			lock_guard<mutex> lock(mtx);
			running = false;
		}
		cv.notify_all();
	}
};

