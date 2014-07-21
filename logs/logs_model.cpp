#include "logs_model.h"
#include "../additional_thread/itc_object.h"
#include "../MKPA_state.h"
#include "../xmlreader/myxmlreader.h"
#include "../log_message.hpp"

MonitorLogsThread::MonitorLogsThread(QObject* parent) : th_running(true)
{
	
}

void MonitorLogsThread::run()
{
	try
	{
		setPriority(QThread::HighPriority);
		while(th_running)
		{
			Sleep(10);
			while(!logs.isEmpty())
			{
				mutex.lock();
				QVariantList val;
				val.swap(logs);
				mutex.unlock();

				LOGSMODEL::Instance().addLogList(val);
				
				if(!th_running)
					break;
			}
		}
	}
	CATCH_EXCEPTION("MonitorLogsThread::run()");
}

void MonitorLogsThread::stopThread()
{
	//Trace T("MonitorLogsThread::stopThread");
	th_running = false;
}

void MonitorLogsThread::addLogsList(QVariantList& log_list)
{
	//Trace T("MonitorLogsThread::addLogsList");
	mutex.lock();
	logs.append(log_list);
	mutex.unlock();
}

int LogListModel::max_time_elapsed = 3000;

LogListModel::LogListModel(QObject* parent) : QAbstractListModel(parent), max_row_count(1000), write_to_add_file(false),
	limit_virtual_rows(100), virtual_rows_count(0), all_strs_count(0), pause(false), hide_logs(true), prev_rows_count(0)
{
	str_list = boost::circular_buffer<QString>(max_row_count);
	pause_str_list = boost::circular_buffer<QString>(max_row_count);
}

void LogListModel::startWriteToAddFile(const QString& fname)
{
	write_to_add_file = true;
	add_str_count = 0;
	setFileName(add_file, fname);
}
void LogListModel::stopWriteToAddFile()
{
	write_to_add_file = false;
	add_file.close();
}

void LogListModel::setMainFile(const QString& name)
{
	setFileName(file, name);
}

void LogListModel::setFileName(QFile& f, QString name)
{
	try
	{
		//Trace T(QString("LogListModel::setFileName name %1").arg(name).toStdString());
		if(f.isOpen())
			f.close();

		f.setFileName(name);
		f.open(QIODevice::WriteOnly | QIODevice::Text);
	}
	CATCH_EXCEPTION("LogListModel::setFileName()");
}

QString LogListModel::getFileName()
{
	//Trace T("LogListModel::getFileName");
	return QFileInfo(file).fileName();
}

void LogListModel::addStr(QString str)
{
	try
	{
		//Trace T(QString("LogListModel::addStr str %1").arg(str).toStdString());
		time.restart();
		QString add_str = str;
		addNumber(str, all_strs_count);
		str_list.push_back(str);

		if(filter_obj.checkText(str) && !pause)
			vis_str_list.push_back(str);

		file.write(QString("%1\n").arg(str).toUtf8());
		if(write_to_add_file)
		{
			addNumber(add_str, add_str_count);
			add_file.write(QString("%1\n").arg(add_str).toUtf8());
		}
		if((++virtual_rows_count) >= limit_virtual_rows)
		{
			virtual_rows_count = 0;
			save();
		}
	}
	CATCH_EXCEPTION("LogListModel::addStr()");
}
void LogListModel::addNumber(QString& str, int& str_count)
{
	QString row_count_str = QString("%1: ").arg(++str_count, 6, 10, QChar('0'));
	str.replace("\n", "\n" + QString().fill(' ', row_count_str.size() + LOGSMODEL::Instance().getPadding()));
	str = QString(QString("%1%2").arg(row_count_str).arg(str));
}


void LogListModel::save()
{
	try
	{
		//Trace T("LogListModel::save");
		file.close();
		file.open(QIODevice::Append | QIODevice::Text);
		if(write_to_add_file)
		{
			add_file.close();
			add_file.open(QIODevice::Append | QIODevice::Text);
		}
	}
	CATCH_EXCEPTION("LogListModel::save()");
}

int LogListModel::getMaxRowCount()
{
	return max_row_count;
}

void LogListModel::setMaxRowCount(int max)
{
	//Trace T(QString("LogListModel::setMaxRowCount max %1").arg(max).toStdString());
	max_row_count = max;
	str_list = boost::circular_buffer<QString>(max_row_count);
	pause_str_list = boost::circular_buffer<QString>(max_row_count);
	vis_str_list = boost::circular_buffer<QString>(100);
}

void LogListModel::setVisibleMaxRowCount(int max)
{
	vis_str_list = boost::circular_buffer<QString>(max);
}

void LogListModel::setLimitVirtualRows(int limit)
{
	//Trace T(QString("LogListModel::setLimitVirtualRows limit %1").arg(limit).toStdString());
	limit_virtual_rows = limit;
}

int LogListModel::rowCount(const QModelIndex& parent) const
{
	try
	{
		//Trace T(QString("LogListModel::rowCount parent_row %1").arg(parent.row()).toStdString());
		return vis_str_list.size();
	}
	CATCH_EXCEPTION("LogListModel::rowCount()");
	return 0;
}

void LogListModel::clearLogs()
{
	try
	{	
		//Trace T("LogListModel::clearLogs");
		beginResetModel();
		
		vis_str_list.clear();
		pause ? pause_str_list.clear() : str_list.clear();

		endResetModel();
	}
	CATCH_EXCEPTION("LogListModel::clearLogs()");
}

QVariant LogListModel::data(const QModelIndex& index, int role) const
{
	//Trace T(QString("LogListModel::data index_row %1 role %2").arg(index.row()).arg(role).toStdString());
	QVariant ret_val = QVariant();
	try
	{
		if(role == Qt::DisplayRole)
			ret_val = vis_str_list.at(index.row());//(pause ? pause_str_list : str_list).at(index.row());
	}
	CATCH_EXCEPTION("LogListModel::data()");
	return ret_val;
}

void LogListModel::updateVisibleList()
{
	//Trace T("LogListModel::updateVisibleList");
	//filter_obj.
	FilterObj* tmp_fo = &filter_obj;
	vis_str_list.clear();
	if(pause)
		std::copy_if(pause_str_list.begin(), pause_str_list.end(), std::back_inserter(vis_str_list), [tmp_fo](QString str){ return tmp_fo->checkText(str);});
	else
		std::copy_if(str_list.begin(), str_list.end(), std::back_inserter(vis_str_list), [tmp_fo](QString str){ return tmp_fo->checkText(str);});

	reset();
}

void LogListModel::setPause(bool flag)
{
	try
	{
		//Trace T(QString("LogListModel::setPause flag %1").arg(flag).toStdString());
		pause = flag;
		if(pause)
		{
			pause_str_list.clear();
			pause_str_list = str_list;
		}
		else
			updateVisibleList();
	}
	CATCH_EXCEPTION("LogListModel::setPause()");
}

void LogListModel::hide(bool _hide)
{
	//Trace T(QString("LogListModel::hide _hide %1").arg(_hide).toStdString());
	hide_logs = _hide;
}

void LogListModel::updateStrs()
{
	//Trace T("LogListModel::updateStrs");
	
	if(!hide_logs && !pause)
	{
		if(time.elapsed() < max_time_elapsed)
		{
			prev_rows_count = str_list.size();
			reset();
		}
	}
}

void LogListModel::resetUpdateTime()
{
	//Trace T("LogListModel::resetUpdateTime");
	time.restart();
}

bool LogListModel::addFilter(const QString& fl, bool state)
{
	//Trace T(QString("LogListModel::addFilter fl %1 state %2").arg(fl).arg(state).toStdString());
	bool ret = filter_obj.addFilter(fl, state);
	if(ret)
		updateVisibleList();
	return ret;
	
}

bool LogListModel::removeFilter(const QString& fl, bool state)
{
	//Trace T(QString("LogListModel::removeFilter fl %1 state %2").arg(fl).arg(state).toStdString());
	bool ret = filter_obj.removeFilter(fl, state);
	if(ret)
		updateVisibleList();
	return ret;
}


Logs_Model::Logs_Model(QObject* parent) : QObject(parent),	consoleMode(false), 
	journalModel(NULL), protocolsModel(NULL), padding(0), void_updates(0), save_for_iok(false), filters_settings(NULL), need_show_logs(false)
{
	
	journalModel = new LogListModel;
	protocolsModel = new LogListModel;
	
	start_date_time = QDateTime(QDateTime::currentDateTime());
	filters_settings = new QSettings(QCoreApplication::applicationDirPath() + "/filter_settings.ini",QSettings::IniFormat);

	//Файл содержащий информацию об изменении состояний устройств
	
	DeviceMsgReader device_msg_reader;
	
	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/devices_map.xml"))
		msg_decoding_mask = device_msg_reader.getDevicesMsg();

	filters_settings->setIniCodec("UTF-8");
	if(!QFile::exists(filters_settings->fileName()))
		makeDefaultFilterSettings(filters_settings);

	QString cur_dt_str = start_date_time.toString("yyyy.MM.dd_HH.mm.ss");

	dev_names.insert(2, "МБК02");
	dev_names.insert(3, "АСН-Е");
	dev_names.insert(4, "МБК04");
	dev_names.insert(5, "БЭЧ-Е");
	dev_names.insert(6, "14Р733");
	dev_names.insert(7, "МБК07М");
	dev_names.insert(9, "БУП-Е");
	dev_names.insert(10, "БАО-В");
	dev_names.insert(22, "БКИС");

	connect(&updateTimer, SIGNAL(timeout()), this, SLOT(updateModel()));
	connect(&db, SIGNAL(makeErrorMsg(QString)), this, SLOT(addProtocol(QString)));
	updateTimer.setInterval(2000);
	updateTimer.start();

	monLogsThread.start();
};

Logs_Model::~Logs_Model()
{
	monLogsThread.stopThread();
	timer.stop();
	status_file.close();
	saveDataToFile();
	ibep_file.close();

	if(journalModel)
		delete journalModel;
	
	if(protocolsModel)
		delete protocolsModel;

	if(consoleMode)
		test_file.close();


	if(filters_settings)
		delete filters_settings;
};

void Logs_Model::makeOutPutFiles()
{
	try
	{
		max_prot_rows = std::div((QApplication::desktop()->height() / 1.5), QFontMetrics(instruments::journalFont()).height()).quot;
		//Trace T("Logs_Model::makeOutPutFiles");
		QString cur_dt_str = start_date_time.toString("yyyy.MM.dd_HH.mm.ss");

		QDir appDir(QCoreApplication::applicationDirPath());
		
		QString dv_dir = instruments::fullPath(op->get(ClientOptions::DV_STATUS).toString());
	
		if(!appDir.exists(dv_dir))
			appDir.mkpath(dv_dir);

		status_file.setFileName(QString("%1/%2%3").arg(dv_dir).arg(cur_dt_str).arg("_statusLog.txt"));
		ibep_file.setFileName(QString("%1/%2%3").arg(dv_dir).arg(cur_dt_str).arg("_ibep_state.txt"));

		status_file.open(QIODevice::Append | QIODevice::Text);
		ibep_file.open(QIODevice::Append | QIODevice::Text);


		QString log_path = instruments::fullPath(op->get(ClientOptions::LOGS).toString());
		if(!appDir.exists(log_path))
			appDir.mkpath(log_path);
		
		QString j_name = QString("%1/Журнал %2.txt").arg(log_path).arg(cur_dt_str);
		
		journalModel->setMainFile(QString("%1/Журнал %2.txt").arg(log_path).arg(cur_dt_str));
		protocolsModel->setMainFile(QString("%1/Протокол %2.txt").arg(log_path).arg(cur_dt_str));

		QFileInfo j_fi(j_name);
		db.createJournalDB(j_fi.completeBaseName(), j_fi.canonicalPath());

		int limit = (op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		journalModel->setLimitVirtualRows(limit);
		protocolsModel->setLimitVirtualRows(limit);

		test_path = QString("%1/Тестовые запуски/%2").arg(appDir.path()).arg(cur_dt_str);

		connect(&timer, SIGNAL(timeout()), this, SLOT(saveDataToFile()));
	
		timer.setInterval(op->get(ClientOptions::SYS_WRITE_LOG_DEL).toInt());
		timer.start();
	}
	CATCH_EXCEPTION("Logs_Model::makeOutPutFiles()");
}

void Logs_Model::saveDataToFile()
{
	try
	{
		//Trace T("Logs_Model::saveDataToFile");
		journalModel->save();
		db.flashJournalData();
		protocolsModel->save();
		ibep_file.close();
		ibep_file.open(QIODevice::Append | QIODevice::Text);
	}
	CATCH_EXCEPTION("Logs_Model::saveDataToFile()");
}

void Logs_Model::setConsoleMode(bool enable)
{
	try
	{
		//Trace T(QString("Logs_Model::setConsoleMode enable %1").arg(enable).toStdString());
		consoleMode = enable;
		if(enable)
		{
			QDir appDir(QCoreApplication::applicationDirPath());
			if(!appDir.exists(test_path))	
				appDir.mkpath(test_path);
			
			test_file.setFileName(QString("%1/Запуск.txt").arg(test_path));
	 		test_file.open(QIODevice::Append | QIODevice::Text);
		}
		else
			test_file.close();
	}
	CATCH_EXCEPTION("Logs_Model::setConsoleMode()");
}
void Logs_Model::strToTestFile(QString str)
{
	try
	{
		//Trace T(QString("Logs_Model::strToTestFile str %1").arg(str).toStdString());
		if(consoleMode)
			test_file.write(QString(str + "\n").toUtf8());
	}
	CATCH_EXCEPTION("Logs_Model::setConsoleMode()");
}
void Logs_Model::addLog(const QString& value)
{
	try
	{
		MsgJournalInfoForDB db_msg_data;
		//db_msg_data.dt = value
		QRegExp rx("\\d+\\.\\d+\\.\\d+_\\d+\\:\\d+\\:\\d+");
		int pos = 0;
		if(rx.indexIn(value, pos) != -1)
			db_msg_data.dt = rx.cap(0);
		//Trace T(QString("Logs_Model::addLog value %1").arg(value).toStdString());
		db_msg_data.offset_b = journalModel->getFile().pos();//позиция до записи сообщения
		if(value.count("\n") > max_prot_rows)
		{
			QStringList msg_parts = cutMsg(value);
			int i = 1;
			journalModel->addStr("Сообщение превысило допустимое количество строк и было разбито на части." + *msg_parts.begin());
			for(QStringList::iterator itr(msg_parts.begin() + 1), end(msg_parts.end()); itr != end; ++itr)
				journalModel->addStr(QString("Часть № %1%2").arg(++i).arg(*itr));
		}
		else
			journalModel->addStr(value);

		db_msg_data.offset_e = journalModel->getFile().pos();//позиция после записи сообщения
		db.addJournalMsg(db_msg_data);

		void_updates = 0;
		if(!updateTimer.isActive())
			updateTimer.start();
	}
	CATCH_EXCEPTION("Logs_Model::addLog()");
}

void Logs_Model::protocolFromMonitor(QVariantList message_list)
{
	foreach(QVariant val, message_list)
		LOGSMODEL::Instance().addProtocol(val.toString());
}

void Logs_Model::logsFromMonitor(QVariantList message_list)
{
try
	{
		mutex.lock();
		bool tmp_flag = need_show_logs;
		mutex.unlock();
		if(tmp_flag)
			monLogsThread.addLogsList(message_list);
	}
	CATCH_EXCEPTION("Logs_Model::logsFromMonitor()");
}

qint64 LogListModel::writeToFile(QString& str)
{
	time.restart();
	QString row_count_str = QString("%1: ").arg(++all_strs_count, 6, 10, QChar('0'));
	str.replace("\n", "\n" + QString().fill(' ', row_count_str.size() + LOGSMODEL::Instance().getPadding()));
	QString tmp_str(QString("%1%2").arg(row_count_str).arg(str));

	return file.write(QString("%1\n").arg(tmp_str).toUtf8());
}

void Logs_Model::addLogList(const QVariantList& message_list)
{
	try
	{
		for(QVariantList::const_iterator itr = message_list.begin(); itr != message_list.end(); ++itr)
		{
			MsgJournalInfoForDB db_msg_data;
			
			std::stringstream tmp_str;
			if(itr->type() == QVariant::List)
			{
				QRegExp rx("\\d+\\:\\d+\\:\\d+\\.\\d+\\.\\d+");
				int pos = 0;

				QVariantList tmp_vals = itr->toList();
				ClientMessage::MsgTypes msgType = static_cast<ClientMessage::MsgTypes>(tmp_vals.first().toInt());
				if ((msgType < ClientMessage::msgMAX) && (msgType > ClientMessage::msgINVALID))
				{
					db_msg_data.msg_type = msgType;
					if(db_msg_data.msg_type == ClientMessage::msgMkoMessage)
 					{
						if((tmp_vals.count() < 7))
						{
							/*addProtocol(QString("Неправильный формат сообщения МКО: неверное количество данных %1 вместо 7")\
								.arg(tmp_vals.count()));*/

							continue;
						}						
						db_msg_data.receive = tmp_vals[1].toInt();
						if(rx.indexIn(tmp_vals[2].toString(), pos) != -1)
							db_msg_data.dt = rx.cap(0);

						tmp_str << tmp_vals[2].toString().toStdString();

						int addr = tmp_vals[3].toInt();
						int sub_addr = tmp_vals[4].toInt();
						QString time_dev_changed = tmp_vals[6].toString();
						if(tmp_vals[5].canConvert<QVariantList>())
						{
							QVariantList tmp_words_list = tmp_vals[5].toList();
							QString tmp_dev_name = "";
							QMap<int, QString>::iterator dev_itr = dev_names.find(addr);
							if (dev_itr != dev_names.end())
							{
								if((sub_addr == 17) && ((addr == 2) || (addr == 4)))
								{
									if(addr == 2) 
										tmp_dev_name = "14Р732";

									if(addr == 4)
										tmp_dev_name = "ЛКА-05";
								}
								else
									tmp_dev_name = dev_itr.value();
							}
							int i = 0;
							QStringList desc_data;
							if (!tmp_words_list.empty())
								tmp_str << "\n";


							db_msg_data.ab = addr;
							db_msg_data.sub_ab = sub_addr;

							db_msg_data.words_count = tmp_words_list.count();

							for(QVariantList::const_iterator words_itr(tmp_words_list.begin()), \
								words_end(tmp_words_list.end()); words_itr != words_end; ++words_itr)
							{
								int word = words_itr->toInt();
								QString decode_str = "";
								if(tmp_vals.first().toBool())
								{
									QStringList params;
									if(show_name)
									{
										decode_str = decodeSrvWord(addr, sub_addr, i, word, params);
										if(!decode_str.isEmpty())
										{
											desc_data.push_back(QString("%1").arg(word, 4, 16, QChar('0')).toUpper() \
												+ QString(" -%1%2").arg(ok_word_wrap ? "\n\t" : " ").arg(decode_str)); 
											if(!tmp_dev_name.isEmpty())
											{
												for(QStringList::const_iterator itr(params.begin()), end(params.end()); itr != end; ++itr)
												{
													QString full_dev_name = QString("%1/%2").arg(tmp_dev_name).arg(*itr);
													QString state = *(++itr);
													MKPASTATE::Instance().SetBKUPIModuleState(full_dev_name, state, \
														QString("%1_%2_%3_%4").arg(addr).arg(sub_addr).arg(i).arg(word, 0, 16));
												}
											}
										}
									}
								}

								QString fmt = " %1";
								if (i == 16)
									fmt = "\n %1";
								else if ((i > 0) && (i % 4 == 0))
									fmt = "  %1";

								tmp_str << fmt.arg(word, 4, 16, QChar('0')).toUpper().toStdString();
								db_msg_data.data += fmt.arg(word, 4, 16, QChar('0')).toUpper();

								++i;
							}

							for(auto itr(desc_data.begin()), end(desc_data.end());  itr != end; ++itr)
								tmp_str << "\n" + itr->toStdString();
						}
						statusChangeToFile(time_dev_changed);
					}
					else
					{
						if(tmp_vals.count() > 1)
						{
							QVariant val = tmp_vals.at(1);
							if(val.type() == QVariant::String)
							{
								QString str = val.toString();
								if(rx.indexIn(str, pos) != -1)
									db_msg_data.dt = rx.cap(0);

								tmp_str << str.toStdString();
							}
							else
							{
								addProtocol(QString("Неправильный формат сообщения: если тип сообщения не МКО, то после индентификатора должна\
																		идти строка, по факту %1").arg(val.typeName()));
								continue;
							}
						}
						else
						{
							addProtocol("Неправильный формат сообщения: пришел только индентификатор.");
							continue;
						}
					}
				}
				else
				{
					addProtocol(QString("Неправильный формат сообщения: неверный индентификатор сообщения: %1")\
					.arg(msgType));
					continue;
				}
				
			}
			else
			{
				addProtocol("Неправильный формат сообщения: расшифровка невозможна. Нет данных индентификатора и содержания сообщения");
				continue;
			}
			
			db_msg_data.offset_b = journalModel->getFile().pos();//позиция до записи сообщения
			int not_show_strs_ind = journalModel->getMaxRowCount(), n = message_list.count();

			if(not_show_strs_ind < n)
			{
				journalModel->writeToFile(QString(tmp_str.str().c_str()));
				++not_show_strs_ind;
			}
			else
			{
				QString full_str(tmp_str.str().c_str());
				if(full_str.count('\n') > max_prot_rows)
				{
					QStringList msg_parts = cutMsg(tmp_str.str().c_str());
					int i = 1;
					journalModel->addStr(QString("Сообщение превысило допустимое количество строк и было разбито на части.\n" + *msg_parts.begin()));
					for(QStringList::iterator itr(msg_parts.begin() + 1), end(msg_parts.end()); itr != end; ++itr)
						journalModel->addStr(QString("Часть № %1%2").arg(++i).arg(*itr));
				}
				else
					journalModel->addStr(full_str);
			}
			db_msg_data.offset_e = journalModel->getFile().pos();//позиция после записи сообщения
			db.addJournalMsg(db_msg_data);
		}
		void_updates = 0;
		if(!updateTimer.isActive())
			updateTimer.start();
	}
	CATCH_EXCEPTION("Logs_Model::addLogList()");
}
QStringList Logs_Model::cutMsg(QString str)
{
	try
	{
		//Trace T(QString("Logs_Model::cutMsg str %1").arg(str).toStdString());
		QStringList ret_list;
		QRegExp rx("\n");
		int pos = 0, line_counter = 0, st_pos = 0;
		while((pos = rx.indexIn(str, pos)) != -1)
		{
			++line_counter;
			if(line_counter == max_prot_rows)
			{
				ret_list.push_back(str.mid(st_pos, pos - st_pos));
				st_pos = pos;
				line_counter = 0;
			}
			pos += rx.matchedLength();
		}
		if(str.length() != (st_pos + 1))
			ret_list.push_back(str.right(str.length() - st_pos));
		return ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::cutMsg()");
	return QStringList();
}

void Logs_Model::addProtocol(const QString& value)
{
	try
	{
		//Trace T(QString("Logs_Model::addProtocol value %1").arg(value).toStdString());
		QString padding_str = QString().fill(' ', padding);
		if(value.count("\n") > max_prot_rows)
		{
			QStringList msg_parts = cutMsg(value);
			int i = 1;
			protocolsModel->addStr(QString("%1 Сообщение превысило допустимое количество строк и было разбито на части. %2").arg(padding_str).arg(*msg_parts.begin()));
			for(QStringList::iterator itr(msg_parts.begin() + 1), end(msg_parts.end()); itr != end; ++itr)
			{
				QString tmp_str = QString("%1 Часть № %2%3").arg(padding_str).arg(++i).arg(*itr);
				
				protocolsModel->addStr(tmp_str);
				if(save_for_iok)
					iok_data_list.push_back(tmp_str);
			}
		}
		else
		{
			QString tmp_str = padding_str + value;
			protocolsModel->addStr(tmp_str);
			if(save_for_iok)
				iok_data_list.push_back(tmp_str);
		}
		void_updates = 0;
		if(!updateTimer.isActive())
			updateTimer.start();
	}
	CATCH_EXCEPTION("Logs_Model::addProtocol()");
}
//Функция создания настроек фильтра по умолчанию
void Logs_Model::makeDefaultFilterSettings(QSettings* settings)
{
	try
	{
		//Trace T("Logs_Model::makeDefaultFilterSettings");
		QVariantList status_list;
		status_list.push_back(true);
		settings->setValue("СЧБИ", status_list);
		settings->sync();
	}
	CATCH_EXCEPTION("Logs_Model::makeDefaultFilterSettings()");
}

QStringList Logs_Model::getFiltersNames()
{
	try
	{

		QSqlQuery squery = db.query(ClientDB::OPTIONS, QString("SELECT * FROM %1").arg(db.getTableName(ClientDB::OP_FILTERS)));
		QSqlRecord rec = squery.record();
		QStringList ret_list;
		while(squery.next())
		{
			QString filter_name = squery.value(rec.indexOf("filter")).toString();
			ret_list.push_back(filter_name);
		}

		return ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::getFiltersNames()");
	return QStringList();
}

QStringList Logs_Model::getChosenFiltersNames()
{
	try
	{
		QSqlQuery squery = db.query(ClientDB::OPTIONS, QString("SELECT * FROM %1").arg(db.getTableName(ClientDB::OP_CH_FILTERS)));
		QSqlRecord rec = squery.record();
		QStringList ret_list;
		while(squery.next())
		{
			QString filter_name = squery.value(rec.indexOf("filter")).toString();
			ret_list.push_back(filter_name);
		}
		return ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::getChosenFiltersNames()");
	return QStringList();
}

QVariantList Logs_Model::getFilterValue(QString name)
{
	try
	{
		QVariantList ret_list;
		QSqlQuery squery = db.query(ClientDB::OPTIONS, QString("SELECT state FROM %1 WHERE filter = '%2'").arg(db.getTableName(ClientDB::OP_FILTERS)).arg(name));
		QSqlRecord rec = squery.record();
		if(squery.next())
		{
			QString str_state = squery.value(0).toString();
			for(QString::iterator itr(str_state.begin()), end(str_state.end()); itr != end; ++itr)
				ret_list.push_back(itr->digitValue());
		}
		//Trace T(QString("Logs_Model::getFilterValue name %1").arg(name).toStdString());
		return  ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::getChosenFiltersNames()");
	return QVariantList();
}

void Logs_Model::addChosenFilter(QString name)
{
	try
	{
		if(name.isEmpty())
			return;

		QString db_table = db.getTableName(ClientDB::OP_CH_FILTERS);
		//Trace T(QString("Logs_Model::addChosenFilter name %1").arg(name).toStdString());
		QSqlQuery squery = db.query(ClientDB::OPTIONS, QString("SELECT filter FROM %1 WHERE filter = '%2'").arg(db_table).arg(name));

		if(squery.next())
			return;

		db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES (NULL, '%2');").arg(db_table).arg(name));
		emit filterChosenChanged(name, Qt::Checked);
	}
	CATCH_EXCEPTION("Logs_Model::addChosenFilter()");
}

void Logs_Model::removeChosenFilter(QString name)
{
	try
	{
		//Trace T(QString("Logs_Model::removeChosenFilter name %1").arg(name).toStdString());
		db.query(ClientDB::OPTIONS, QString("DELETE FROM %1 WHERE filter = '%2'").arg(db.getTableName(ClientDB::OP_CH_FILTERS)).arg(name));
		emit filterChosenChanged(name, Qt::Unchecked);
	}
	CATCH_EXCEPTION("Logs_Model::removeChosenFilter()");
}

void Logs_Model::setFilterValueToSettings(QString full_name, QVariant value)
{
	try
	{
		//Trace T(QString("Logs_Model::setFilterValueToSettings cut_name %1 full_name %2 value %3").arg(cut_name).arg(full_name).arg(instruments::QVariantToString(value, false)).toStdString());
		if(full_name.isEmpty())
			return;

		QVariantList state_list = value.toList();
		QString state_str = "";
		for(auto itr(state_list.begin()), end(state_list.end()); itr != end; ++ itr)
			state_str += QString::number(itr->toInt());
		
		db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES ('%2', '%3');").arg(db.getTableName(ClientDB::OP_FILTERS)).arg(full_name).arg(state_str));
	}
	CATCH_EXCEPTION("Logs_Model::setFilterValueToSettings()");
}

void Logs_Model::removeFilterFromSettings(QString key)
{
	try
	{
		//Trace T(QString("Logs_Model::removeFilterFromSettings cut_name %1 key %2").arg(cut_name).arg(key).toStdString());
		QStringList tmp_list = getChosenFiltersNames();
		if(tmp_list.contains(key))
			removeChosenFilter(key);

		db.query(ClientDB::OPTIONS, QString("DELETE FROM %1 WHERE filter = '%2'").arg(db.getTableName(ClientDB::OP_FILTERS)).arg(key));
	}
	CATCH_EXCEPTION("Logs_Model::removeFilterFromSettings()");
}

void Logs_Model::setPause(bool pause)
{
	try
	{
		//Trace T(QString("Logs_Model::setPause pause %1").arg(pause).toStdString());
		journalModel->setPause(pause);
		protocolsModel->setPause(pause);
	}
	CATCH_EXCEPTION("Logs_Model::setPause()");
}

QString Logs_Model::decodeSrvWord(int addr, int sub_addr, int word_num, int word, QStringList& params)
{
	try
	{
		QString ret_str="";
		/*Trace T(QString("Logs_Model::decodeSrvWord addr %1 sub_addr %2 word_num %3 word %4 params %5")
			.arg(addr).arg(sub_addr).arg(word_num).arg(word).arg(params.join(", ")).toStdString());*/
		//Надо вернуть QMap<QString, QString> description, state
		if(msg_decoding_mask.isEmpty())
			return "";

		QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask[addr][sub_addr][word_num];

		for(QVector<BitStrVal>::iterator i(bit_str_vals_map.begin()), end(bit_str_vals_map.end()); i != end; ++i)
		{
			unsigned short key_val = word;
			unsigned short max_val = (i->getStartBitNum() + i->getBitsCount());
			if(max_val > 16)
				return (ret_str += QString("Ошибка выход за пределы слова (номер бита %1 количество бит под значение %2)").arg(i->getStartBitNum()).arg(i->getBitsCount()));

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

void Logs_Model::statusChangeToFile(const QString& time)
{
	try
	{
		//Trace T(QString("Logs_Model::statusChangeToFile time %1").arg(time).toStdString());
		status_file.write(QString("\n%1_%2 %3 %4")
			.arg(QDate::currentDate().toString("yyyy.MM.dd"))
			.arg(time.isEmpty() ? QTime::currentTime().toString("HH:mm:ss") : time)
			.arg(MKPASTATE::Instance().getStates())
			.arg(MKPASTATE::Instance().getIbepState())
		.toUtf8());
		status_file.close();
		status_file.open(QIODevice::Append | QIODevice::Text);
	}
	CATCH_EXCEPTION("Logs_Model::statusChangeToFile()");
}

void Logs_Model::Init()
{	
	try
	{
		connect(&db, SIGNAL(errorMsg(QString)), this, SLOT(addProtocol(QString)));
		
		setFJFilesToDB(journalModel->getFileName(), JOURNAL);
		setFJFilesToDB(protocolsModel->getFileName(), PROTOCOL);
	}
	CATCH_EXCEPTION("Logs_Model::Init()");
}

void Logs_Model::updateLogOptions()
{
	//Trace T("Logs_Model::updateLogOptions");
	ok_word_wrap = op->get(ClientOptions::LN_OK_WORD_WRAP).toBool();
	show_name = op->get(ClientOptions::LN_OK_SHOW_NAME).toBool();
}

void Logs_Model::setOptions(ClientOptions* options)
{
	try
	{
		//Trace T("Logs_Model::setOptions");
		op = options;

		makeOutPutFiles();

		journalModel->setMaxRowCount(op->get(ClientOptions::SYS_MAX_VISIBLE_ROWS).toInt());
		journalModel->setLimitVirtualRows(op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		journalModel->setVisibleMaxRowCount(op->get(ClientOptions::LN_SHOW_PJ_ROWS_MAX).toInt());
		protocolsModel->setMaxRowCount(op->get(ClientOptions::SYS_MAX_VISIBLE_ROWS).toInt());
		protocolsModel->setLimitVirtualRows(op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		protocolsModel->setVisibleMaxRowCount(op->get(ClientOptions::LN_SHOW_PJ_ROWS_MAX).toInt());
		
		updateLogOptions();

	}
	CATCH_EXCEPTION("Logs_Model::setOptions()");
}

void Logs_Model::clientCatcherError(QString err, bool add_to_protocol)
{
	/*try
	{*/
		//Trace T(QString("Logs_Model::clientCatcherError err %1 add_to_protocol %2").arg(err).arg(add_to_protocol).toStdString());
		QFile errors_file(QCoreApplication::applicationDirPath() + "/client_errors.txt");
		QString str_err = QString("%1 %2").arg(instruments::getCurDT()).arg(err);
		if(errors_file.open(QIODevice::Append | QIODevice::Text))
			errors_file.write(str_err.toUtf8());

		if(add_to_protocol)
			addProtocol("В программе возникла ошибка: " + str_err);

		errors_file.close();
		if(!consoleMode)
			showError(str_err);
	/*}
	catch(std::exception exp) 
	{ 
		if(!consoleMode)
			showError(QString("Ошибка обработки ошибки ").arg(exp.what()));
	}
	catch(...)
	{
		if(!consoleMode)
			showError("Ошибка обработки ошибки НЕИЗВЕСТНАЯ ОШИБКА!");
	}*/
}

QList<DBFileInfo> Logs_Model::getDBFiles(QString condition)
{
	try
	{
		return db.getFiles(QString("SELECT * FROM %1 %2").arg(db.getTableName(ClientDB::A_FILES)).arg(condition));
	}
	CATCH_EXCEPTION("Logs_Model::getDBFiles()");
	return QList<DBFileInfo>();
}

void Logs_Model::showError(QString err_msg)
{
	//Trace T(QString("Logs_Model::showError err_msg %1").arg(err_msg).toStdString());
	static QTextCodec* codec = QTextCodec::codecForName("CP1251");
	MessageBoxA(NULL, codec->fromUnicode(err_msg + ".\nОбратитесь к разработчику!"), codec->fromUnicode("В программе возникла ошибка"), MB_ICONERROR);
}

void Logs_Model::setPadding(int _padding)
{
	//Trace T(QString("Logs_Model::setPadding _padding %1").arg(_padding).toStdString());
	padding = _padding;
}

int Logs_Model::getPadding()
{
	return padding;
}

void Logs_Model::updateModel()
{
	//Trace T("Logs_Model::updateModel");
	journalModel->updateStrs();
	protocolsModel->updateStrs();
}

QStringList Logs_Model::getFJFilesFromDB(Logs_Model::fileTypes type)
{
	try
	{
		QSqlQuery q = db.query(ClientDB::ARCHIVE, QString("SELECT * FROM %1 WHERE type = '%2'").arg(db.getTableName(ClientDB::A_PJ_FILES)).arg((type == PROTOCOL) ? "П" : "Ж"));
		QSqlRecord rec = q.record();
		QStringList files;
		while(q.next())
			files.push_back(q.value(rec.indexOf("fname")).toString());
		
		return files;
	}
	CATCH_EXCEPTION("Logs_Model::getFJFilesFromDB()");
	return QStringList();
}

void Logs_Model::setFJFilesToDB(QString f_name, Logs_Model::fileTypes type)
{
	try
	{
		db.query(ClientDB::ARCHIVE, QString("INSERT INTO %1 VALUES ('%2', '%3');").arg(db.getTableName(ClientDB::A_PJ_FILES)).arg(f_name).arg((type == PROTOCOL) ? "П" : "Ж"));
	}
	CATCH_EXCEPTION("Logs_Model::setFJFilesToDB");
}

QSqlQuery Logs_Model::queryToDB(ClientDB::DBS db_ind, QString query)
{
	return db.query(db_ind, query);
}

void Logs_Model::delFileArchiveTable(QString fname)
{
	db.query(ClientDB::ARCHIVE, QString("DELETE FROM %1 WHERE fname = '%2'").arg(db.getTableName(ClientDB::A_PJ_FILES)).arg(fname));
}


void Logs_Model::setIokFlag(bool iok_flag)
{
	//Trace T(QString("Logs_Model::setIokFlag iok_flag %1").arg(iok_flag).toStdString());
	save_for_iok = iok_flag;
	iok_data_list.clear();
}

QString Logs_Model::getDevName(int addr, int sub_addr)
{
	//Trace T(QString("Logs_Model::getDevName addr %1 sub_addr %2").arg(addr).arg(sub_addr).toStdString());
	if(sub_addr == 17)
	{
		if(addr == 2)
			return "14Р732";

		if(addr == 4)
			return "ЛКА-05";
	}
	return dev_names.contains(addr) ? dev_names.value(addr) : "";
}

void Logs_Model::updateDBOption(int ind, QVariant val, QString desc)
{
	QString tb_name = db.getTableName(ClientDB::OP_OPTIONS);
	QString res = instruments::QVariantToString(val, false);
	if(res.isEmpty())
		res = "\"\"";
	db.query(ClientDB::OPTIONS, QString("UPDATE %1 SET val = %2 WHERE key = %3").arg(tb_name).arg(res).arg(ind));
}

QVariant Logs_Model::optionFromDB(int ind)
{
	QString str_query = QString("SELECT * FROM %1 WHERE key = %2").arg(db.getTableName(ClientDB::OP_OPTIONS)).arg(ind);
	QSqlQuery squery = db.query(ClientDB::OPTIONS, str_query);
	if(squery.next())
	{
		QSqlRecord rec =  squery.record();
		return squery.value(rec.indexOf("val")).toString();
	}
	else 
		return "";
}

bool Logs_Model::containsOptionInDB(int ind)
{
	QString str_query = QString("SELECT * FROM %1 WHERE key = %2").arg(db.getTableName(ClientDB::OP_OPTIONS)).arg(ind);
	QSqlQuery squery = db.query(ClientDB::OPTIONS, str_query);
	return squery.next();
}

void Logs_Model::insertOptionToDB(int ind, QVariant val, QString desc)
{
	QString tb_name = db.getTableName(ClientDB::OP_OPTIONS);
	db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES (%2, %3, '%4')").arg(tb_name).arg(ind).arg(instruments::QVariantToString(val, false)).arg(desc));
}

QString Logs_Model::getDbTableName(ClientDB::TABLES table)
{
	return db.getTableName(table);
}

void Logs_Model::startAdditionalJP(QString common_name)
{
	QString cur_dt_str = start_date_time.toString("yyyy.MM.dd_HH.mm.ss");
	QString log_path = instruments::fullPath(op->get(ClientOptions::LOGS).toString());

	QString j_fname = QString("%1/%2 Журнал %3.txt").arg(log_path).arg(common_name).arg(cur_dt_str);
	QString p_fname = QString("%1/%2 Протокол %3.txt").arg(log_path).arg(common_name).arg(cur_dt_str);

	journalModel->startWriteToAddFile(j_fname);
	protocolsModel->startWriteToAddFile(p_fname);
	
	QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "changeLogsTabHeader", Qt::DirectConnection, Q_ARG(QString, QFileInfo(j_fname).fileName()), Q_ARG(QString, QFileInfo(p_fname).fileName()));
}

void Logs_Model::stopAdditionalJP()
{
	journalModel->stopWriteToAddFile();
	protocolsModel->stopWriteToAddFile();

	QMetaObject::invokeMethod(&LOGSMODEL::Instance(), "changeLogsTabHeader", Qt::DirectConnection, Q_ARG(QString, ""), Q_ARG(QString, ""));
}

void Logs_Model::saveIbepState(QString state_str)
{
	QString time = "";//ITCObject::Instance().getServerTime();
	ibep_file.write(QString("\n%1_%2 %3")
		.arg(QDate::currentDate().toString("yyyy.MM.dd"))
		.arg(time.isEmpty() ? QTime::currentTime().toString("HH:mm:ss") : time)
		.arg(state_str)
		.toUtf8());
}




