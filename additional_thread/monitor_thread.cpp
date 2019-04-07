#include <QString>
#include "monitor_thread.h"
#include "../xmlreader/myxmlreader.h"
#include "../log_message.hpp"
#include <Windows.h>
#include "itc_object.h"
#include "../MKPA_state.h"


//структура командного слова сообщения МКО
//
union MkoWord
{
	quint16 cw;				 // командное слово целиком
	struct
	{
		quint16 count : 5,    // число сл.данных / команда
			subadr : 5,   // подадрес
			tr : 1,       // направление передачи(1-чт.ОУ)
			adr : 5;
	};
};

MsgCatcher::MsgCatcher(QObject* parent) 
	: QObject(parent), monitor_connection_lost(false), need_kika(false), 
	decode_flags(0), stop_flag(false)
{
}

void MsgCatcher::getTimeMark()
{
	if(!con_res)
	{
		LOGSMODEL::Instance().addProtocol("Используется локальное время.\nМонитор не выбран в списке подключаемых серверов");
		monitor_connection_lost = true;
	}
	int connect_attempt = 0;
	QString tmp_time = "";
	//если потеряно подключение, время ожидания возвращения прошло и удалось снова к монитору подключиться
	while (tmp_time.isEmpty() && !monitor_connection_lost)
	{
		if (mon->getSLOTObj()->is_connected())
		{
			QVariantList tmp_list;
			tmp_list << tmp_time;
			mon->getSLOTObj()->dynamic_call("timeStamp(QString&)", tmp_list);
			tmp_time = tmp_list.at(0).toString();
		}
		else
			connect_mon();
		if(++connect_attempt >= 4)
		{
			LOGSMODEL::Instance().addProtocol("Потеря соединения с монитором(отсутствует временная метка сервера).\nИспользуется локальное время.");
			monitor_connection_lost = true;
		}
	}
	if(monitor_connection_lost)
		tmp_time = QTime::currentTime().toString("HH:mm:ss");
	
	QMetaObject::invokeMethod(&ITCObject::Instance(), "setSrvTime", Q_ARG(QString, tmp_time));
	emit timeMarkUpdated(tmp_time);
}

void MsgCatcher::updateLogOptions(quint16 flags)
{
	QMutexLocker lock(&mutex);
	decode_flags = flags;
}

int MsgCatcher::connect_mon()
{
	try
	{
		con_res = CON_FAIL;
		//Trace T("ServerController::connect_mon");
		std::shared_ptr<RPC_SLOT_Thread> slot_thr;
		std::shared_ptr<RPC_SIGNAL_Thread> signal_thr;
		slot_thr = std::shared_ptr<RPC_SLOT_Thread>(new RPC_monitor_SLOT_Thread());
		signal_thr = std::shared_ptr<RPC_SIGNAL_Thread>(new RPC_monitor_SIGNAL_Thread());
		slot_thr->set_connection_params(ITCObject::Instance().readMonitorConnectAddr(), ITCObject::Instance().readMonitorConnectSlotPort());
		signal_thr->set_connection_params(ITCObject::Instance().readMonitorConnectAddr(), ITCObject::Instance().readMonitorConnectSignalPort());
		mon = std::shared_ptr<SrvData>(new SrvData(slot_thr, signal_thr));

		QString err_str;
		while (!mon->connect_to_srv() || !err_str.isEmpty())
		{
			if (LOGSMODEL::Instance().isConsoleMode())//Если режим из консоли продолжаем без подключения
			{
				LOGSMODEL::Instance().strToTestFile("Монитор недоступен");
				con_res = CONTINUE;
				break;
			}
			int flags = err_str.isEmpty() ? ask_reconnect::bfAll : ask_reconnect::bfContinue | ask_reconnect::bfCancel;

			QMetaObject::invokeMethod(&ITCObject::Instance(), "askReconnect",
				Qt::DirectConnection, Q_ARG(int*, &con_res), Q_ARG(QString, QString("монитором \n%1").arg(err_str)), Q_ARG(int, flags));
			WaitForSingleObject(ITCObject::Instance().connectToServer, INFINITE);
			ResetEvent(ITCObject::Instance().connectToServer);
			//Продолжить работу без подключения к серверу
			if ((con_res == CONTINUE) || (con_res == QDialog::Rejected))
			{
				monitor_connection_lost = true;
				return con_res;
			}
		}
		

		connect(this, SIGNAL(timeMarkUpdated(QString)), &ITCObject::Instance(), SLOT(setSrvTime(QString)));
		connect(this, SIGNAL(finishedExec(QVariant)), &ITCObject::Instance(), SLOT(setMonExecRes(QVariant)));
		connect(&ITCObject::Instance(), SIGNAL(getPanelNames(QStringList&)), this, SLOT(getPanelNames(QStringList&)), Qt::DirectConnection);
		connect(&ITCObject::Instance(), SIGNAL(logsFromMonitor(QVariantList)), this, SLOT(decodeMsgs(QVariantList)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(toLogList(QVariantList)), &ITCObject::Instance(), SIGNAL(logsFromMonitor(QVariantList)), Qt::DirectConnection);
		connect(&LOGSMODEL::Instance(), SIGNAL(needTimeMark()), this, SLOT(getTimeMark()), Qt::DirectConnection);
		connect(&LOGSMODEL::Instance(), SIGNAL(needMonitorExec(QString, QVariantList, bool)), this, SLOT(exec(QString, QVariantList, bool)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(toProtocolList(QVariantList)), &LOGSMODEL::Instance(), SLOT(protocolFromMonitor(QVariantList)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(keepClientAlive(int&)), this, SLOT(keepClientAlive(int&)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(OnboardTimeTick(int, QDateTime)), &ITCObject::Instance(), SIGNAL(updateBVandUTC(int, QDateTime)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(BvStateChanged(int)), &ITCObject::Instance(), SIGNAL(updateBVState(int)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(newPUPS(int)), &ITCObject::Instance(), SIGNAL(newPUPS(int)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(newBAOData(QString, int)), &ITCObject::Instance(), SIGNAL(newBAOData(QString, int)), Qt::DirectConnection);
		connect(mon->getSIGNALObj().get(), SIGNAL(warm_data(bool, bool)), &ITCObject::Instance(), SIGNAL(warm_data(bool, bool)), Qt::DirectConnection);

		connect(mon->getSIGNALObj().get(), SIGNAL(tmChanged(QVariantList)), &ITCObject::Instance(), SIGNAL(tmChanged(QVariantList)), Qt::QueuedConnection);
		connect(&ITCObject::Instance(), &DataStructure::setBAOFlagsSignal, this, &MsgCatcher::setBAOFlags);
		connect(&ITCObject::Instance(), &DataStructure::type_BAO_signal, this, &MsgCatcher::setBAOType);
		docs = mon->generateDocs();

		bool tmp_flag;
		bool tmp_warm;
		ITCObject::Instance().getBAOFlags(tmp_flag, tmp_warm);
		std::dynamic_pointer_cast<RPC_monitor_SLOT_Thread>(slot_thr)->get_monitor_obj()->setBAOFlags(tmp_flag, tmp_warm);
		
		bool type_BAO = false;
		ITCObject::Instance().setBAOType(type_BAO);
		std::dynamic_pointer_cast<RPC_monitor_SLOT_Thread>(slot_thr)->get_monitor_obj()->setBAOType(type_BAO);

		QVariantList tmp_list;
		tmp_list << QVariant(panel_list);
		mon->getSLOTObj()->dynamic_call("getPanelNames(QStringList&)", tmp_list);
		panel_list = tmp_list.at(0).toStringList();
		//mon.get()->getPanelNames(panel_list);

		con_res = CON_SUCCESS;
		return con_res;
	}
	CATCH_EXCEPTION("ServerController::connect_mon()");
	con_res = CON_FAIL;
	return con_res;
}

void MsgCatcher::setBAOFlags(bool flag, bool warm)
{
	mon->getSLOTObj()->dynamic_call("setBAOFlags(bool, bool)", QVariantList() << flag << warm);
}

void MsgCatcher::setBAOType(bool bao_type)
{
	mon->getSLOTObj()->dynamic_call("setBAOType(bool)", QVariantList() << bao_type);
}
void MsgCatcher::exec(QString exec_str, QVariantList params, bool is_property)
{
	//QVariant exec_val = (is_property) ? mon->property(exec_str.toLocal8Bit())
	//						  : mon->dynamicCall(exec_str.toLatin1(), params);
	
	QVariant exec_val = mon->getSLOTObj()->dynamic_call(exec_str, params);

	emit finishedExec(exec_val);
}


QString MsgCatcher::decodeSrvWord(int addr, int sub_addr, int word_num, int word, QStringList& params)
{
	try
	{
		QString ret_str="";

		//Надо вернуть QMap<QString, QString> description, state
		if(msg_decoding_mask.isEmpty())
			return "";

		QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask.value(DeviceMsgReader::convertToIndex(addr, sub_addr, word_num), QVector<BitStrVal>());
		bool ok_word_wrap = quint16(WORD_WRAP) & decode_flags;
		bool show_name = quint16(SHOW_OK_NAME) & decode_flags;
		for(QVector<BitStrVal>::iterator i(bit_str_vals_map.begin()), end(bit_str_vals_map.end()); 
				i != end; ++i)
		{
			unsigned short key_val = word;
			unsigned short max_val = (i->getStartBitNum() + i->getBitsCount());
			if(max_val > 16)
				return (ret_str += (QString("Ошибка выход за пределы слова (номер бита %1 ") + 
										"количество бит под значение %2)")
											.arg(i->getStartBitNum())
											.arg(i->getBitsCount())
						);

			key_val = key_val <<  (16 - max_val);
			key_val = key_val >> (16 - max_val + i->getStartBitNum());

			QString str_val = i->getStrVal(key_val);

			if(!str_val.isEmpty())
			{
				params << i->getDesc() << str_val;
				str_val = i->getDesc() + " " + str_val;
			}
			QString name = i->getName();

			QString tmp_str = QString("%1 = %2(%3)")
				.arg(name.isEmpty() ? "отсутствует название ОК" : name)
				.arg(key_val)
				.arg(str_val.isEmpty() ? "Нет описания" : str_val);
			if(!str_val.isEmpty() || show_name)
				ret_str += QString("%1;%2").arg(show_name ? tmp_str : str_val).arg(ok_word_wrap ? "\n\t" : " ");
		}
		ret_str.chop(1);
		return ret_str;
	}
	CATCH_EXCEPTION("Logs_Model::decodeSrvWord()");
	return "";
}

QString MsgCatcher::getDevName(int addr, int sub_addr, const QMap<int, QString>& devNames)
{
	QString tmp_dev_name = "";
	QMap<int, QString>::const_iterator dev_itr = devNames.find(addr);
	if (dev_itr != devNames.end())
	{
		tmp_dev_name = dev_itr.value();
		if(addr == 2) 
			if (sub_addr == 17)
				tmp_dev_name = "14Р732";
			else
				tmp_dev_name = "МБК02";

		if(addr == 4)
			if (sub_addr == 17)
				tmp_dev_name = "ЛКА-05";
			else
				tmp_dev_name = "МБК04";
			
	}
	return tmp_dev_name;
}

void MsgCatcher::decodeMKOMsg(const QVariantList& tmp_vals, MsgJournalInfoForDB& db_msg_data, 
									 QTextStream& ss_stream, QTextStream& fs_stream)
{		
	QMutexLocker lock(&mutex);
	db_msg_data.receive = tmp_vals[1].toBool();

	fs_stream << tmp_vals[2].toString();

	int addr = tmp_vals[3].toInt();
	int sub_addr = tmp_vals[4].toInt();
	//QString time_dev_changed = tmp_vals[6].toString();
	QVariant val = tmp_vals[5];
	if(val.canConvert<QVariantList>())
	{
		QVariantList tmp_words_list = val.toList();
		QString tmp_dev_name = getDevName(addr, sub_addr, dev_names);
		
		QStringList desc_data;
		if (!tmp_words_list.empty())
			fs_stream << "\n";
		else
		{
			MkoWord cwd;
			cwd.cw = tmp_vals[9].toInt();
			if ((tmp_vals[10].toInt() != 0xFF) && (cwd.count != 0))
				fs_stream << " === NO SD === ";
		}
		db_msg_data.ab = addr;
		db_msg_data.sub_ab = sub_addr;
		
		db_msg_data.words_count = tmp_words_list.count();
		bool decode_ok = quint16(DECODE_OK) & decode_flags;
		std::stringstream word_str;
		int i = 0;
		bool ok_word_wrap = quint16(WORD_WRAP) & decode_flags;
		for(QVariantList::const_iterator words_itr(tmp_words_list.begin()), \
			words_end(tmp_words_list.end()); words_itr != words_end; ++words_itr, ++i)
		{
			int word = words_itr->toInt();
			
			if(decode_ok)
			{
				QString decode_str = "";
				QStringList params;
				decode_str = decodeSrvWord(addr, sub_addr, i + 1, word, params);
				if(!decode_str.isEmpty())
				{
					desc_data.push_back(QString("%1").arg(word, 4, 16, QChar('0')).toUpper() \
						+ QString(" -%1%2").arg(ok_word_wrap ? "\n\t" : " ").arg(decode_str));
					if(!tmp_dev_name.isEmpty())
					{
						for(auto itr(params.begin()), end(params.end()); itr != end; ++itr)
						{
							QString full_dev_name = QString("%1/%2").arg(tmp_dev_name).arg(*itr);
							QString state = *(++itr);
							MKPASTATE::Instance().SetBKUPIModuleState(full_dev_name, state, \
								QString("%1_%2_%3_%4").arg(addr).arg(sub_addr).arg(i).arg(word, 0, 16));
						}
					}
				}
			}

			QString fmt = " %1";

			if(i && !(i % 16)) 
				fmt = "\n %1";
			else if(i && !(i % 4)) 
				fmt = "  %1";

			fs_stream << fmt.arg(word, 4, 16, QChar('0')).toUpper();
			db_msg_data.data += QString("%1").arg(word, 4, 16, QChar('0')).toUpper();
		}
		if(quint16(SHOW_LOGS) & decode_flags)
			ss_stream << fs_stream.readAll();
		if(decode_ok)
			fs_stream << desc_data.join("\n");
	}
}

void MsgCatcher::dataForKika(const QVariantList& data, QVariantList& kika_list)
{
	if(data.count() < 12)
		return;

	QVariantList tmp_exchange;
	tmp_exchange << data.value(6);//timestamp
	tmp_exchange << data.at(7);//mko
	tmp_exchange << data.at(8);//line
	tmp_exchange << data.at(1);//direction
	tmp_exchange << data.at(6);//mko
	tmp_exchange << data.at(9);//cwd
	tmp_exchange << (data.at(10).toInt() != 0xFF) << data.at(10);//swd
	tmp_exchange << data.at(5);//data
	tmp_exchange << data.at(11);//errors
	kika_list << QVariant(tmp_exchange);
}

void MsgCatcher::log_timer_timeout()
{
	try
	{
		QVariantList kika_list;
		log_mutex.lock();
		QVariantList list;
		list.swap(loglist);
		log_mutex.unlock();
		static const QRegExp rx("(\\d\\d)\\:(\\d\\d)\\:(\\d\\d)\\.(\\d{3,3})\\.(\\d{3,3})");
		bool need_str_show = true;
		if (list.isEmpty())
			return;
		
		int mko_ms_count = 0;
		int other_ms_count = 0;
		SRPCSignalClass::Instance().toLog(QString("decoding mko messages buffer size %1").arg(list.count()));
		for(QVariantList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
		{
			if(stop_flag)
			{
				SRPCSignalClass::Instance().toLog("======stop_flag======");
				disconnect(this, SLOT(decodeMsgs(QVariantList)));
				return;
			}
			if(need_kika)
				dataForKika(itr->toList(), kika_list);

			MsgJournalInfoForDB db_msg_data;
			
			QString full_str, show_str;
			QTextStream fs_stream(&full_str), ss_stream(&show_str);
			if(itr->type() == QVariant::List)
			{
				QVariantList tmp_vals = itr->toList();
				ClientMessage::MsgTypes msgType = static_cast<ClientMessage::MsgTypes>(tmp_vals.first().toInt());
				if ((msgType < ClientMessage::msgMAX) && (msgType > ClientMessage::msgINVALID))
				{
					
					db_msg_data.msg_type = msgType;
					if(db_msg_data.msg_type == ClientMessage::msgMkoMessage)
					{
						if((tmp_vals.count() < 7))
							continue;

						int pos = 0;
						if(rx.indexIn(tmp_vals[2].toString(), pos) != -1)
						{
							db_msg_data.dt = quint64(rx.cap(1).toUInt()) * 0xD693A400 
								+ quint64(rx.cap(2).toUInt()) * 0x03938700 
								+ quint64(rx.cap(3).toUInt()) * 0x000F4240
								+ quint64(rx.cap(4).toUInt()) * 0x03E8
								+ rx.cap(5).toUInt();
						}

						need_str_show = (decode_flags & SHOW_LOGS);
						decodeMKOMsg(tmp_vals, db_msg_data, ss_stream, fs_stream);
						mko_ms_count++;
					}
					else
					{
						if(tmp_vals.count() > 1)
						{
							QVariant val = tmp_vals.at(1);
							int pos = 0;
							if(rx.indexIn(val.toString(), pos) != -1)
							{
								db_msg_data.dt = quint64(rx.cap(1).toUInt()) * 0xD693A400 
									+ quint64(rx.cap(2).toUInt()) * 0x03938700 
									+ quint64(rx.cap(3).toUInt()) * 0x000F4240
									+ quint64(rx.cap(4).toUInt()) * 0x03E8
									+ rx.cap(5).toUInt();
							}
							if(val.type() == QVariant::String)
							{
								fs_stream << val.toString();
								ss_stream << val.toString();
								other_ms_count++;
							}
							else
							{
								LOGSMODEL::Instance().addProtocol(QString("Неправильный формат сообщения: если тип сообщения не МКО, то после индентификатора должна\
																		идти строка, по факту %1").arg(val.typeName()));
								continue;
							}
						}
						else
						{
							LOGSMODEL::Instance().addProtocol("Неправильный формат сообщения: пришел только индентификатор.");
							continue;
						}
					}
				}
				else
				{
					LOGSMODEL::Instance().addProtocol(QString("Неправильный формат сообщения: неверный индентификатор сообщения: %1")\
					.arg(msgType));
					continue;
				}
			}
			else
			{
				LOGSMODEL::Instance().addProtocol("Неправильный формат сообщения: расшифровка невозможна. Нет данных индентификатора и содержания сообщения");
				continue;
			}
			LOGSMODEL::Instance().processDecodedMsg(show_str, full_str, db_msg_data, need_str_show);
		}

		SRPCSignalClass::Instance().toLog(QString("decoded %1 mko messages, %2 other messages").arg(mko_ms_count).arg(other_ms_count));

		if(need_kika)
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "msgToKika", Qt::QueuedConnection, Q_ARG(QVariantList, kika_list));
	}
	CATCH_EXCEPTION("MsgCatcher::log_timer_timeout()");

}

void MsgCatcher::decodeMsgs(const QVariantList& list)
{
	log_mutex.lock();
	loglist.append(list);
	SRPCSignalClass::Instance().toLog(QString("received %1 mko msgs. new buffer size %2").arg(list.count()).arg(loglist.count()));
	log_mutex.unlock();
}

MonitorLogsThread::MonitorLogsThread(QObject* parent) 
	: QThread(parent), msg_catcher(nullptr)
{
	/*dev_names.insert(2, "МБК02");
	dev_names.insert(3, "АСН-Е");
	dev_names.insert(4, "МБК04");
	dev_names.insert(5, "БЭЧ-Е");
	dev_names.insert(6, "14Р733");
	dev_names.insert(7, "МБК07М");
	dev_names.insert(9, "БУП-Е");
	dev_names.insert(10, "БАО-В");
	dev_names.insert(22, "БКИС");*/

	DeviceMsgReader device_msg_reader;

	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/okdata.xml"))
	{
		msg_decoding_mask = device_msg_reader.getDevicesMsg();
		dev_names = device_msg_reader.getDevicesNames();
	}
}

int MonitorLogsThread::connectToMonitor()
{
	if(isRunning() && !stopThread())
		return MsgCatcher::CON_FAIL;

	con_mon_promise = /*boost*/std::promise<int>();

	start();
	return con_mon_promise.get_future().get();
}

void MonitorLogsThread::run()
{	

	try
	{

		setPriority(QThread::HighPriority);

		msg_catcher = new MsgCatcher;

		connect(this, SIGNAL(updateLogOptions(quint16)), msg_catcher, SLOT(updateLogOptions(quint16)));

		msg_catcher->setDevNames(dev_names);
		msg_catcher->setDecodingMask(msg_decoding_mask);
		msg_catcher->setKikaFlag(QCoreApplication::arguments().contains("--service"));

		int tmp_con_res = msg_catcher->connect_mon();
		if (tmp_con_res == MsgCatcher::CON_SUCCESS)
			QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "updateDocs", Q_ARG(QString, msg_catcher->getDocumentation()));

		con_mon_promise.set_value(tmp_con_res);
		if (tmp_con_res != MsgCatcher::CON_SUCCESS)
			return;

		LOGSMODEL::Instance().updateLogOptions();

		QCoreApplication::processEvents();
		log_timer = new QTimer;
		connect(log_timer, SIGNAL(timeout()), msg_catcher, SLOT(log_timer_timeout()));
		log_timer->start(500);
		exec();
	}
	CATCH_EXCEPTION("MonitorLogsThread::run()");
}

bool MonitorLogsThread::stopThread()
{
	//Trace T("MonitorLogsThread::stopThread");
	quit();
	if(isRunning())
	{
		msg_catcher->stopDecode();
		return wait(65000);
	}
	
	return true;
}

void MsgCatcher::getPanelNames(QStringList& panel_list)
{
	panel_list = this->panel_list;
}