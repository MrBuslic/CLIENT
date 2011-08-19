#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>
#include <windows.h>
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>
#include <QScriptEngine>
#include "../main_page/configdialog.h"

class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> MyStructure;

class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<DataStructure>;
	DataStructure(QObject* parent=0);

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
	static QScriptValue changeMode(QScriptContext* ctx, QScriptEngine*eng);
private:
	QString fileName;
	QString filePath;
	QMutex mutex;
	QString head;
	QString name;
	QVariantList values;
};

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
	static QScriptValue execFunction(QScriptContext* ctx, QScriptEngine*eng); 
	void run();
	void setEngine(QScriptEngine* engine);
	void stopThread();
	void emitSignalChangeMode(QString modeName)
	{
		emit changeMode(modeName);
	}
signals:
	void execFinish();
	void changeMode(QString modeName);
private:
	QString fileName;
	bool flag;
	void connectDirectivesToEngine(QScriptEngine* eng,QString name,QString header);
	QScriptEngine* engine;

};


#endif