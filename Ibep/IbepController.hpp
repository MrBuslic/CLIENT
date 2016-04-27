#ifndef IBEPCONTROLLER_H
#define IBEPCONTROLLER_H

#include "MyTcpController.hpp"
#include "../logs/logs_model.h"
#include <qmutex.h>
#include <QTime>
#include <QCoreApplication>

struct IbepCommand
{
public:
	enum TYPE{ONLY_COMMAND = 0, COMMAND_WITH_ANSWER = 1, COMMAND_WITH_FIX_ANSWER = 2};
	IbepCommand(QByteArray _command = QByteArray(), QByteArray _header = QByteArray(), TYPE _type = COMMAND_WITH_FIX_ANSWER) 
		: command(_command), header(_header), type(_type), res(false)
	{
		answer_count = answer.count();
	}
	QByteArray command;
	QByteArray header;
	QByteArray answer;
	int answer_count;
	TYPE type;
	bool res;
};

class IBEPController  : public MyTcpController
{
	Q_OBJECT
public:
	IBEPController(QObject* parent = 0) 
		: MyTcpController(parent), need_tm(false), working(true), need_exec(false), tm_on(true)
	{
	}
	QMutex mtx;
	void setTM(bool on)
	{
		tm_on = on;
	}
	virtual void run() 
	{
		working = true;
		setSocket(new QTcpSocket);
		disconnectFromDevice();
		if(!connectToDevice())
			return;

		while(working)
		{
			try
			{
			
				while(tm_on && need_tm)
				{
					readTM();
					QCoreApplication::processEvents();

					if(!working)
						break;
				}

				mtx.lock();
				bool tmp_exec = need_exec;
				mtx.unlock();

				if(tmp_exec)
				{
					bool res = false;

					mtx.lock();
					IbepCommand tmp = cur_command;
					mtx.unlock();
					if(tmp.type == IbepCommand::ONLY_COMMAND)
						res = sendCommand(tmp.command);

					if(cur_command.type == IbepCommand::COMMAND_WITH_ANSWER)
					{
						res = sendCommand(tmp.command);

						if(res)
								res = readAnswer(tmp.answer, tmp.header, tmp.answer_count);
					}
			

					if(tmp.type == IbepCommand::COMMAND_WITH_FIX_ANSWER)
					{
						res = sendCommandAndCheckRes(tmp.command, tmp.header);
						if(res)
							tmp.answer = tmp.header;
					}
					mtx.lock();
					need_exec = false;
					cur_command.answer = tmp.answer;
					cur_command.res = res;
					mtx.unlock();
				}
				else
					magicSleep();

				if(withClear())
					clearSocketReceiveData();
			}
			catch (std::exception& err)
			{
				LOGSMODEL::Instance().addLog(QString("Возникла ошибка потока ИБЭП: %1").arg(err.what()));
			}
			catch (...)
			{
				LOGSMODEL::Instance().addLog("Возникла неизвестная ошибка потока ИБЭП");
			}
		}
		disconnectFromDevice();
	};
	virtual bool readTM() = 0;
	virtual bool contactorON(const unsigned char num, bool with_protection) = 0;//num 1 - коммутир, 2 - некоммутир, 3 - обе
	virtual bool contactorOFF(const unsigned char num, bool with_protection) = 0;//num 1 - коммутир, 2 - некоммутир, 3 - обе
	virtual bool allContactorStates(unsigned char& states_byte) = 0;//0-5 бит = 1-6 номер контактора
	virtual bool setU(float new_U) = 0;
	virtual bool setUWithWrite(float new_U) = 0;
	bool stopThread()
	{
		working = false;
		return wait(30000);
	}
	void setWorking(bool flag)
	{
		working = flag;
	}
	bool isWorking()
	{
		return working;
	}
	void startTM()
	{
		need_tm = true;
	}
	void stopTM()
	{
		need_tm = false;
	}
	static QString getrStrByRes(bool res)
	{
		return QString("%1").arg(res ? "успешно" : "с ошибками");
	}
	bool execCommand(const QByteArray& com_for_exec, IbepCommand::TYPE type, QByteArray& answer = QByteArray(), const int answer_count = 0)
	{
		QTime time;
		mtx.lock();
		cur_command =  IbepCommand(com_for_exec, answer, type);
		if(answer_count)
			cur_command.answer_count = answer_count;

		need_exec = true;
		mtx.unlock();
		time.start();
		while(!commandIsExec() && (time.elapsed() < 60000))
		{
			msleep(250);
			QCoreApplication::processEvents();
		}
		mtx.lock();
		answer = cur_command.answer;
		mtx.unlock();
		return cur_command.res;
	}
private:
	IbepCommand cur_command;
	bool working;
	bool need_tm;
	bool tm_on;
	bool need_exec;
	QFile log_file;
	QTextStream log_stream;
private:
	bool commandIsExec()
	{
		mtx.lock();
		bool tmp = !need_exec;
		mtx.unlock();
		return tmp;
	}
signals:
	void avar(const QString& err);
};

#endif//IBEPCONTROLLER_H