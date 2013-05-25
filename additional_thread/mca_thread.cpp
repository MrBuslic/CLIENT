#include "mca_thread.h"
#include <Windows.h>


/*void MCAThread::run()
{
		::CoInitialize(0);
	
		int event_loop_time_delay = op->get(ClientOptions::SYS_EVENT_LOOP_DEL).toInt();

		while(execute)
		{
			Sleep(event_loop_time_delay);
			QApplication::processEvents(QEventLoop::EventLoopExec);
		}

		::CoUninitialize();
}*/