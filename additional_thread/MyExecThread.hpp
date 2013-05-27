#ifndef MYEXECTHREAD_HPP
#define MYEXECTHREAD_HPP
#include <QThread>
#include "../client_options.h"
#include <QApplication>
#include <Windows.h>
#include <QStringList>
class MyExecThread : public QThread
{
public:
	MyExecThread(QObject* parent = 0) : execute(true)
	{};
	/**
	 *	\brief Остановить поток
	 */
	void stopThread()
	{
		execute = false;
	}
	/**
	*	\brief Задание настроек
	*	Задание интервала опроса (в мсек) подтверждения окончания ввода данных оператором
	*	\param options - настройки программы
	*/
	void setOptions(const ClientOptions* options)
	{
		op = options;
	}
protected:
	virtual void run()
	{
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();

		while(execute)
		{
			Sleep(event_loop_time_delay);
			QApplication::processEvents(QEventLoop::EventLoopExec);
		}
	}
	///Флаг продолжения работы потока(true - продолжить работу, false - завершить поток)
	bool execute;
	///Настройки программы
	const ClientOptions* op;
};

#endif //MYEXECTHREAD_HPP