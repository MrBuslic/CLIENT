
#include "execThread.h"
#include "AppServer.h"
DataStructure::DataStructure(QObject*parent):QObject(parent)
{
}

void DataStructure::writeStructure(QString _head, QVariantList _values)
{
	mutex.lock();

	head = _head; 
	values = _values;

	mutex.unlock();
}
void DataStructure::readStructure(QString& _head, QVariantList& _values)
{
	mutex.lock();
	
	_head = head;
	_values = values;

	mutex.unlock();
}
void DataStructure::setResult(QVariant _res)
{
	res =_res;
	emit execFinishh(_res);
}

void MyThread::run()
{
		extern HANDLE hEvent;
		extern DataStructure dataStructure;
		::CoInitialize(0);
		comappLib::MApplication srv;
		while(1)
		{
			WaitForSingleObject(hEvent,INFINITE);
			QString head;
			QVariantList values;
			MyStructure::Instance().readStructure(head,values);
			ResetEvent(hEvent);
			MyStructure::Instance().setResult(srv.dynamicCall(head.toAscii(),values));
		}
		::CoUninitialize();
};