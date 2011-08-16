#ifndef EXECTHREAD_H
#define EXECTHREAD_H
#include <QtGui>
#include <QtCore>
#include <windows.h>
#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>


class DataStructure;

typedef Loki::SingletonHolder<DataStructure, Loki::CreateUsingNew, Loki::NoDestroy> MyStructure;

class DataStructure: public QObject,public boost::noncopyable
{
	Q_OBJECT
public:
	friend struct Loki::CreateUsingNew<DataStructure>;
	DataStructure(QObject* parent=0);

	void writeStructure(QString _head, QVariantList _values);
	void readStructure(QString& _head, QVariantList& _values);
	void setResult(QVariant _res);
private:
	QVariant res;
	QMutex mutex;
	QString head;
	QVariantList values;
signals:
	void execFinishh(QVariant);
};

class MyThread: public QThread
{
public:
	void run();


};

#endif