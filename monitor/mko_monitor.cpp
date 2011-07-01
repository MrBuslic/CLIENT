#include "mko_monitor.h"
#include "../omnibus_libary/omnibus.h"

void Mko_Monitor::run()
{
	try
	{
	OMNIBUS_INTERFACE omnibus;
	int corenum = 1;
	if(omnibus.init_device(1,&corenum)!=0)
		throw "Проверьте подключение OmniBusBox";
	if(!omnibus.config_mon())
		throw "Ошибка при формировании монитора";
	omnibus.start_cores();
	while(!ended)
	{
		QStringList tmp_list = omnibus.read_monitor();
		for (int i=0; i<tmp_list.size(); i++)
		{
			emit mko_log(tmp_list[i]);
		}
	}
	omnibus.card_close();
	}
	catch(char* str)
	{
		emit omniBusError(QString(str));
	}
}

void Mko_Monitor::end_thread()
{
	ended = true;
}
