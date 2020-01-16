#ifndef MYTCPCONTROLLER_HPP
#define MYTCPCONTROLLER_HPP

#include <qobject.h>
#include <qtcpsocket.h>
#include <qthread.h>
#include <qfile.h>
#include <qtimer.h>
#include <qfileinfo.h>
#include <qdir.h>
#include <qdatetime.h>
#include <QTime>

class Logger : public QObject
{
	Q_OBJECT
public: 
	Logger(QObject* parent = 0) : QObject(parent), logging(false)
	{
		
	}
	~Logger()
	{
		stopLog();
	}
	void addStr(const QString& str)
	{
		if(logging)
			stream << str << "\n";
	}
	void setFname(const QString& fname)
	{
		QDir dir(QFileInfo(fname).absolutePath());
		if(!dir.exists())
			dir.mkpath(dir.absolutePath());
		
		file.setFileName(fname);
	}
	void startLog()
	{
		logging = true;
		file.open(QIODevice::WriteOnly | QIODevice::Text);

		stream.setDevice(&file);
		connect(&timer, SIGNAL(timeout()), this, SLOT(flushLog()));
		timer.start(5000);
	}
	void stopLog()
	{
		logging = false;
		timer.stop();
		file.close();
	}
private:
	QFile file;
	QTextStream stream;
	QTimer timer;
	bool logging;
public slots:
	void flushLog()
	{
		stream.flush();
		file.close();
		file.open(QIODevice::Append | QIODevice::Text);
	}
};

class MyTcpController : public QThread
{
	Q_OBJECT
public: 
	MyTcpController(QObject* parent = 0) 
		: QThread(parent), connected(false), socket(0), need_clear(false)
	{
	}
	void setClearReceiveData(bool clear)
	{
		need_clear = clear;
	}
	bool withClear()
	{
		return need_clear;
	}
	void setHost(const QString& host, int port)
	{
		remoteHost = host;  
		remotePort = port;
	}
	~MyTcpController()
	{
		if(socket)
		{
			disconnectFromDevice();
			delete socket;
		}
	}
	bool disconnectFromDevice()
	{
		socket->disconnectFromHost();
		if(socket->state() != QAbstractSocket::UnconnectedState)
			socket->waitForDisconnected(5000);

		bool res = (socket->state() == QAbstractSocket::UnconnectedState);
		if(connected =!res)
			emit toJournal("Отладочная информация: " + socket->errorString());

		return res;
	}
	/*QTcpSocket* getSocket()
	{
		return socket;
	}*/
	void setSocket(QTcpSocket* _socket)
	{
		socket = _socket;
	}
	bool isConnected()
	{
		return connected;
	}
	virtual bool stopThread()
	{return true;}
	bool connectToDevice()
	{
		//socket->open(QIODevice::ReadWrite);
		socket->connectToHost(remoteHost, remotePort);
		bool res = socket->waitForConnected(5000);
		if(!res)
			emit toJournal("Отладочная информация(подключение): " + socket->errorString());
		
		connected = res;
		return res;
	}
	bool sendCommandAndCheckRes(QByteArray& command, const QByteArray& et_answer, unsigned short retry_count = 1)
	{
		bool res = true;
		do
		{
			if(!sendCommand(command))
			{
				res = false;	
				break;
			}

			res = readAndControlAnswer(et_answer);
		}
		while((--retry_count > 0) && !res);

		return res;
	}
	void clearSocketReceiveData()
	{
		//if(socket->waitForReadyRead(500))
			//logger.addStr("clear_" + baToStr(socket->readAll()));
		socket->readAll();
	}

	bool readAnswer(QByteArray& ba, QByteArray search_header, int need_bytes = 0, int wait_time = 30000)
	{
		ba.clear();
		QTime time;
		time.start();
		
		if(!need_bytes)//в 3 байте заголовка длина
			need_bytes = (search_header.count() >= 3) ? search_header.at(2) + 3 : search_header.count();

		QByteArray tmp;
		int pos = 0;
		int empty_tries = 0;
		while(time.elapsed() < wait_time && (ba.count() < need_bytes))
		{
			if((!socket->waitForReadyRead(500)) && (socket->bytesAvailable() == 0))
			{
				empty_tries++;
				if (empty_tries>6)
				{
					emit toJournal("Отладочная информация(чтение данных): " + socket->errorString());
					return false;
				}
				continue;
			}
			empty_tries = 0;
			tmp += socket->readAll();
			int tmp_pos = 0;
			if((tmp_pos = tmp.indexOf(search_header, pos)) != -1)
					ba = tmp.mid(tmp_pos, need_bytes);

			pos = tmp.count() - need_bytes;
		}
		//logger.addStr("tmp_" + baToStr(tmp));
		logger.addStr("<-" + baToStr(ba));
		return true;
	}
	void magicSleep()//need for NEW IBEP
	{
			msleep(100);
	}
	bool sendCommand(QByteArray& command)
	{
		try
		{
				if((socket->state() == QTcpSocket::UnconnectedState) && connected)
				{
					connected = false;
					toJournal(QString("Соединение с абонентом %1 потеряно. %2")
								.arg(socket->peerName())	
								.arg(socket->errorString()));
					stopThread();
					emit connectionLost();
					return false;
				}
				
				logger.addStr("->" + baToStr(command));
				if(need_clear)
					clearSocketReceiveData();
				socket->write(command);
				if(!socket->waitForBytesWritten(5000))
					throw "Отладочная информация(отправка команды): " + socket->errorString();
				
				magicSleep();
				return true;
		}
		catch(const QString& e)
		{
			emit toJournal(e);
		}
		return false;
	}
	void setRemoteData(const QString& host, unsigned short port)
	{
		remoteHost = host;
		remotePort = port;
	}
	QString baToStr(const QByteArray& ba) const
	{
		QString ret_str = "";
		foreach(unsigned char val, ba)
			ret_str += QString("0x%1 ").arg(val, 2, 16, QChar('0'));

		return ret_str;
	}
	void startLog(const QString& fname)
	{
		logger.setFname(fname);
		logger.startLog();
	}
	void stopLog()
	{
		logger.stopLog();
	}
protected:
	virtual bool addCRC(QByteArray& /*ba*/){return true;}
private:
	bool readAndControlAnswer(const QByteArray& etalon/*, unsigned int wait_time = 5000*/)
	{
		QByteArray ba;
		readAnswer(ba, etalon);
		bool res = (ba == etalon);
		logger.addStr("<-" + baToStr(ba));
		if(!res)
			emit toJournal(QString("Несовпадение ответа от устройства (%1) с ответом ожидаемым (%2)").arg(baToStr(ba)).arg(baToStr(etalon)));
		
		return res;
	}
	Logger logger;
	QString remoteHost;
	QTcpSocket* socket;
	unsigned short remotePort;
	bool need_clear;
	bool connected;
signals:
	void toJournal(const QString& str);
	void connectionLost();
};



#endif//MYTCPCONTROLLER_HPP