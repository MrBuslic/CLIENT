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

class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> ITCObject;


class DialogModeExecThread: public QThread
{
	Q_OBJECT

public:
	void run();
	void stopThread();
private:
	bool flag;
signals:
	void execFinish();

};

class AutoModeExecThread: public QThread
{
	Q_OBJECT
public:
	void setBackToAM(bool _backToAM)
	{
		backToAM = _backToAM;
	}
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine*eng); 
	void run();
	void setEngine(QScriptEngine* engine);
	void stopThread();
	static QScriptValue changeMode(QScriptContext* ctx, QScriptEngine*eng);
	void setLAutoModeLC(QString name,QString head,QVariantList params)
	{
		last_com.insert("name",name);
		last_com.insert("head",head);
		last_com.insert("params",params);
	}
public slots:
	void pauseEvaluate()
	{
		paused = true;
	}
	void toDM();
	void stopEvaluate();
	void resumeEvaluate();
	void restartLC();
signals:
	void execFinish(bool stopped);
private:
	QVariantMap last_com;
	bool backToAM;
	bool paused;
	bool stopped;
	QString fileName;
	bool flag;
	QScriptEngine* engine;
	void connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header);
	static void exCom(const QString& name,const QString& head,const QVariantList& params);

};

class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	void pauseWithError(const QString& log_str)
	{
		a_th.pauseEvaluate();
		emit serverError("Ошибка оператора: "+log_str);
	}
	void setLAutoModeLC(QString name,QString head,QVariantList params)
	{
		a_th.setLAutoModeLC(name,head,params);
	}
	HANDLE getAutoModeEvent()
	{	
		return autoModeEvent;
	}
	HANDLE getAutoModePauseEvent()
	{	
		return pauseAutoModeEvent;
	}
	HANDLE getDialogModeEvent()
	{	
		return dialogModeEvent;
	}
	void pausedAutoThread()
	{
		a_th.pauseEvaluate();
		a_th.setBackToAM(true);
	}
	AutoModeExecThread* getAutoModeThread(){return &a_th;};
	DialogModeExecThread* getDialogModeThread(){return &d_th;};
	friend struct Loki::CreateUsingNew<DataStructure>;
	DataStructure(QObject* parent=0);
	~DataStructure()
	{
		statusLogFile->close();
		a_th.stopThread();
		d_th.stopThread();
	}
	void writeStructure(QString _name, QString _head, QVariantList _values);
	void readStructure(QString& _name,QString& _head, QVariantList& _values);
	void setFilePath(QString _filePath)
	{
		filePath = _filePath;
	};
	QString getFilePath()
	{
		return filePath;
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
private:
	HANDLE dialogModeEvent;
	HANDLE autoModeEvent;
	HANDLE pauseAutoModeEvent;
	DialogModeExecThread d_th; 
	AutoModeExecThread a_th;
	QFile* statusLogFile;
	QString fileName;
	QString filePath;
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