#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>
#include <windows.h>
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QScriptEngine>
#include "../main_page/configdialog.h"
#include "../logs/logs_model.h"
#include "../AppServer.h"

enum th_mode {AM,DM};

class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> ITCObject;


class mainExecThread: public QThread
{
	Q_OBJECT

public:
	static void exe();
	void run();
	void stopThread();
private:
	bool flag;

};

class UserExecThread: public QThread
{
	Q_OBJECT
public:
	int getMode()
	{
		return mode;
	}
	void setMode(th_mode md);
	void setLastRes(QVariant _lastRes)
	{
		lastRes = _lastRes;
	}
	QVariant getLastRes()
	{
		return lastRes;
	}
	void passCurProgram()
	{
		currentProgram.clear();
	}
	QString getCurPath()
	{
		return curPath;
	}
	void setCurPath(QString path)
	{
		curPath = path;
	}
	void addProgramToStack(QStringList program,QString fileName)
	{
		commandLIFO.push_front(program);
		fileNameLIFO.push_front(fileName);
	}
	void delayCurrentCommand()
	{
		fileNameLIFO.push_front(curFileName);
		commandLIFO.push_front(currentProgram);
	}
	void setCurrentProgram(QStringList _currentProgram,QString _curFileName)
	{
		currentProgram = _currentProgram;
		curFileName = _curFileName;
	}
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine*eng); 
	static QScriptValue toDialog(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue exit(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue stop(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue execScript(QScriptContext* ctx, QScriptEngine*eng);
	static QScriptValue inInform(QScriptContext* ctx, QScriptEngine*eng);
	
	void run();
	void setEngine(QScriptEngine* engine);
	void stopThread();
	void setLAutoModeLC(QString name,QString head,QVariantList values)
	{
		last_com.insert("name",name);
		last_com.insert("head",head);
		last_com.insert("values",values);
	}

public slots:
	void resume();
	void toDM()
	{
		toDialog(0,0);
		resume();
	}
	void stopEvaluate();
	void restartLC();
signals:
	void execFinishDM();
	void execFinish(bool stopped);
private:
	th_mode mode;
	QVariant lastRes;
	QString curFileName;
	QString curPath;
	QStringList currentProgram;
	QVariantList commandLIFO;
	QStringList fileNameLIFO;
	QMap<QString, QScriptEngine::FunctionSignature> fs_map;
	QVariantMap last_com;
	bool stopped;
	bool flag;
	QScriptEngine* engine;
	void connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header);
};

class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	HANDLE finishUserThreadExec;
	HANDLE serverErrorEvent;
	HANDLE mainThreadStartExe;
	HANDLE mainThreadStopExe;
	HANDLE userThreadExec;
	void controlPanel(const QString& log_str)
	{
		emit serverError("Ошибка оператора: "+log_str);
	}
	UserExecThread* getUserExecThread(){return &u_th;};
	friend struct Loki::CreateUsingNew<DataStructure>;
	DataStructure(QObject* parent=0);
	~DataStructure()
	{
		statusLogFile->close();
		u_th.stopThread();
	}
	void writeStructure(QString _name, QString _head, QVariantList _values);
	void readStructure(QString& _name,QString& _head, QVariantList& _values);
	void setFilePath(QString _filePath)
	{
		u_th.setCurPath(_filePath.left(_filePath.lastIndexOf('/')));
	};
	void setFileName(QString _fileName)
	{
		fileName = _fileName;
	};
	QString getFileName()
	{
		return fileName;
	};
	void emitSignalChangeMode(QString modeName)
	{
		emit changeMode(modeName);
	}
	void writeRes(QVariant _serverResult, QString _log_str)
	{
		mutex.lock();
		serverResult = _serverResult;
		logStr = _log_str;
		mutex.unlock();
	}
	void readRes(QVariant& _serverResult, QString& _log_str)
	{
		mutex.lock();
		_serverResult = serverResult;
		_log_str = logStr;
		mutex.unlock();
	}
private:
	QString logStr;
	QVariant serverResult;
	mainExecThread main_th;
	UserExecThread u_th;
	QFile* statusLogFile;
	QString fileName;
	QMutex mutex;
	QString head;
	QString name;
	QVariantList values;
	void statusChangeToFile(const QString& time);
public slots:
	 /**
	 *	\brief Обработка сообщений от сервера с требованием подтверждения пользователя
	 *
	 *	\param Msg - сообщение с запросом на подтверждение
	 *	\param flag - указатель на результат подтверждения
	 */
	void userAccept(QString Msg, bool& flag);
	 /**
	 *	\brief Обработка сообщений от сервера о состоянии устройств
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния устройств в соответствующую модель #MKPA_state
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 */
	void changeDeviceStatus(QString device, QString Msg,QString time);
	/**
	*	\brief Функция добавления сообщения в Протокол
	*	\param str - сообщение
	*/
	void toProtocols(QString str)
	{
		LOGSMODEL::Instance().addProtocol(str);
	}
	/**
	*	\brief Функция добавления сообщения в Журнал
	*	\param str - сообщение
	*/
	void toLogs(QString str)
	{
		LOGSMODEL::Instance().addLog(str);
	}
signals:
	void changeMode(QString modeName);
	void serverError(const QString& error);
};


#endif