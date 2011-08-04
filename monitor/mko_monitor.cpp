#include "mko_monitor.h"
#include "../omnibus_libary/omnibus.h"

void Mko_Monitor::run()
{
	try
	{
	int corenum = 1;
	OMNIBUS_INTERFACE omnibus(CARD_1, static_cast<CORE_NUM>(corenum));

	omnibus.addMonitor(CHANNEL_1);
	omnibus.addMonitor(CHANNEL_2);
	
	OMNI_Monitor* tmp_mon;
	typedef std::list<std::string> string_list;
	string_list tmp_list;

	while(!ended)
	{
		tmp_list.clear();
		tmp_mon = omnibus.getMonitor(CHANNEL_1);
		tmp_mon->read_monitor(tmp_list);
		for (string_list::iterator i=tmp_list.begin(); i!=tmp_list.end(); i++)
		{
			emit mko_log(QString(i->c_str()));
		}

		tmp_list.clear();
		tmp_mon = omnibus.getMonitor(CHANNEL_2);
		tmp_mon->read_monitor(tmp_list);
		for (string_list::iterator i=tmp_list.begin(); i!=tmp_list.end(); i++)
		{
			emit mko_log(QString(i->c_str()));
		}
	}
	}
	catch(std::exception& err)
	{
		emit omniBusError(QString(err.what()));
	}
}

void Mko_Monitor::end_thread()
{
	ended = true;
}
