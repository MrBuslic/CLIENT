#include "logs_model.h"
#include "../additional_thread/itc_object.h"
#include "../MKPA_state.h"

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

void LogListModel::addStr(QString& str)
{
	try
	{
		showStr(str);
		writeStr(str);
	}
	CATCH_EXCEPTION("LogListModel::addStr()");
}

void LogListModel::writeStr(QString& str, bool increment_str_num)
{
	try
	{
		time.restart();
		
		if(write_to_add_file)
		{
			QString add_str = str;
			addNumber(add_str, add_str_count);
			add_file.write(QString("%1\r\n").arg(add_str).toUtf8());
		}

		if(increment_str_num)
			addNumber(str, all_strs_count);

		file.write(QString("%1\r\n").arg(str).toUtf8());
	
		if((++virtual_rows_count) >= limit_virtual_rows)
		{
			SRPCSignalClass::Instance().toLog(QString("%1 gathered %2 lines. saving to file").arg(this->objectName()).arg(virtual_rows_count));
			virtual_rows_count = 0;
			save();
		}
	}
	CATCH_EXCEPTION("LogListModel::addStr()");
}


void LogListModel::showStr(QString& str)
{
	try
	{
		time.restart();
		QMutexLocker locker(&h_p_mutex);
		addNumber(str, all_strs_count);
			str_list.push_back(str);
	
		if(filter_obj.checkText(str) && !pause)
			vis_str_list.push_back(str);
	}
	CATCH_EXCEPTION("LogListModel::addStr()");
}

void LogListModel::addNumber(QString& str, int& str_count)
{
	QString row_count_str = QString("%1: ").arg(++str_count, 6, 10, QChar('0'));
	int padding = LOGSMODEL::Instance().getPadding();
	if(padding > 0)
		str.replace("\n", "\n" + QString().fill(' ', row_count_str.size() + LOGSMODEL::Instance().getPadding()));

	str = QString("%1%2").arg(row_count_str).arg(str);
}


void LogListModel::save()
{
	try
	{
		//Trace T("LogListModel::save");
		mutex.lock();
		file.close();
		file.open(QIODevice::Append);
		//if (!file.flush())
		//	SRPCSignalClass::Instance().toLog(QString("%1 flush error %2").arg(this->objectName()).arg(file.errorString()));
		mutex.unlock();
		if(write_to_add_file)
		{
			add_file.flush();
		}
		SRPCSignalClass::Instance().toLog(QString("%1 LogListModel::save()").arg(this->objectName()));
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

int LogListModel::rowCount(const QModelIndex& /*parent*/) const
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
		{
			QMutexLocker locker(&h_p_mutex);
			pause ? pause_str_list.clear() : str_list.clear();
		}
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
	FilterObj* tmp_fo = &filter_obj;
	vis_str_list.clear();
	
	QMutexLocker locker(&h_p_mutex);
	if(pause)
		std::copy_if(pause_str_list.begin(), pause_str_list.end(), std::back_inserter(vis_str_list), [tmp_fo](QString str){ return tmp_fo->checkText(str);});
	else
		std::copy_if(str_list.begin(), str_list.end(), std::back_inserter(vis_str_list), [tmp_fo](QString str){ return tmp_fo->checkText(str);});

	//reset();
	beginResetModel();
	endResetModel();
}

void LogListModel::setPause(bool flag)
{
	try
	{
		//Trace T(QString("LogListModel::setPause flag %1").arg(flag).toStdString());
		pause = flag;
		if(flag)
		{
			QMutexLocker locker(&h_p_mutex);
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
	bool tmp = !hide_logs && !pause;
	if(tmp)
	{
		if(time.elapsed() < max_time_elapsed)
		{
			QMutexLocker locker(&h_p_mutex);
			prev_rows_count = str_list.size();
//			reset();
			beginResetModel();
			endResetModel();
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
	journalModel(NULL), protocolsModel(NULL), frameModel(NULL), padding(0), void_updates(0), 
	save_for_iok(false), filters_settings(NULL), log_to_db(false), show_mko_logs(true)
	//waitMonitorConnect(CreateEventA(0, false, false, "waitMonitorConnect"))
{
	qRegisterMetaType<MsgJournalInfoForDB>("MsgJournalInfoForDB");
	journalModel = new LogListModel;
	journalModel->setObjectName("journalModel");
	protocolsModel = new LogListModel;
	protocolsModel->setObjectName("protocolsModel");
	frameModel = new LogListModel;
	frameModel->setObjectName("frameModel");
#if _MSC_VER > 1800
	protocol_db_thread = new Protocol_Db_Writer;
	connect(this, &Logs_Model::hasProtocolDbData, protocol_db_thread, &Protocol_Db_Writer::add_message_db, Qt::DirectConnection);
	protocol_db_thread->start();
#endif
	start_date_time = QDateTime(QDateTime::currentDateTime());
	filters_settings = new QSettings(QCoreApplication::applicationDirPath() + "/filter_settings.ini",QSettings::IniFormat);

	//Файл содержащий информацию об изменении состояний устройств
	
	filters_settings->setIniCodec("UTF-8");
	if(!QFile::exists(filters_settings->fileName()))
		makeDefaultFilterSettings(filters_settings);

	connect(&updateTimer, SIGNAL(timeout()), this, SLOT(updateModel()));

	updateTimer.setInterval(2000);
	updateTimer.start();
};

Logs_Model::~Logs_Model()
{
	timer.stop();
	status_file.close();
	saveDataToFile();
	ibep_file.close();
	tm_file.close();

	if(journalModel)
		delete journalModel;

	if(frameModel)
		delete frameModel;
	
	if(protocolsModel)
		delete protocolsModel;

	if(consoleMode)
		test_file.close();


	if(filters_settings)
		delete filters_settings;
#if _MSC_VER > 1800
	if (protocol_db_thread)
	{
		if (protocol_db_thread->isRunning())
		{
			protocol_db_thread->quit();
			protocol_db_thread->wait();
		}
		delete protocol_db_thread;
	}
#endif
};
void Logs_Model::stopThreads()
{
	monLogsThread.stopThread();
	db_th.stopThread();
}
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
		tm_file.setFileName(QString("%1/%2%3").arg(dv_dir).arg(cur_dt_str).arg("_panels_tm.txt"));

		status_file.open(QIODevice::Append | QIODevice::Text);
		ibep_file.open(QIODevice::Append | QIODevice::Text);
		tm_file.open(QIODevice::Append | QIODevice::Text);


		QString log_path = instruments::fullPath(op->get(ClientOptions::LOGS).toString());
		if(!appDir.exists(log_path))
			appDir.mkpath(log_path);
		
		QString j_name = QString("%1/Журнал %2.txt").arg(log_path).arg(cur_dt_str);
		
		journalModel->setMainFile(QString("%1/Журнал %2.txt").arg(log_path).arg(cur_dt_str));
		protocolsModel->setMainFile(QString("%1/Протокол %2.txt").arg(log_path).arg(cur_dt_str));

		QFileInfo j_fi(j_name);
		db_th.db.createJournalDB(j_fi.completeBaseName(), j_fi.canonicalPath());

		int limit = (op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		journalModel->setLimitVirtualRows(limit);
		protocolsModel->setLimitVirtualRows(limit);
		frameModel->setLimitVirtualRows(limit);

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
		////Trace T("Logs_Model::saveDataToFile");
		journalModel->save();
		protocolsModel->save();
		ibep_file.flush();
		tm_file.flush();
		status_file.flush();
		//для очистки оперативы от ДБ
		db_th.db.transactionDB(ClientDB::ARCHIVE);
		db_th.db.commitDB(ClientDB::ARCHIVE);
		db_th.db.transactionDB(ClientDB::OPTIONS);
		db_th.db.commitDB(ClientDB::OPTIONS);
	}
	CATCH_EXCEPTION("Logs_Model::saveDataToFile()");
}

void Logs_Model::setConsoleMode(bool enable)
{
	try
	{
		////Trace T(QString("Logs_Model::setConsoleMode enable %1").arg(enable).toStdString());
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
		////Trace T(QString("Logs_Model::strToTestFile str %1").arg(str).toStdString());
		if(consoleMode)
			test_file.write(QString(str + "\n").toUtf8());
	}
	CATCH_EXCEPTION("Logs_Model::setConsoleMode()");
}
void Logs_Model::addLog(QString value, int msg_type)
{
	try
	{
		MsgJournalInfoForDB db_msg_data;
		QRegExp rx("(\\d\\d)\\:(\\d\\d)\\:(\\d\\d)\\.(\\d{3,3})\\.(\\d{3,3})");
		int pos = 0;
		if(rx.indexIn(value, pos) != -1)
		{
			db_msg_data.dt = quint64(rx.cap(1).toUInt()) * 0xD693A400 
				+ quint64(rx.cap(2).toUInt()) * 0x03938700 
				+ quint64(rx.cap(3).toUInt()) * 0x000F4240
				+ quint64(rx.cap(4).toUInt()) * 0x03E8
				+ rx.cap(5).toUInt();
		}
		bool need_show = true;
		db_msg_data.msg_type = msg_type;
		processDecodedMsg(value, value, db_msg_data, need_show);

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

qint64 LogListModel::writeToFile(QString& str)
{
	time.restart();
	QString row_count_str = QString("%1: ").arg(++all_strs_count, 6, 10, QChar('0'));
	int padding = LOGSMODEL::Instance().getPadding();
	if(padding > 0)
		str.replace("\n", "\n" + QString().fill(' ', row_count_str.size() + LOGSMODEL::Instance().getPadding()));
	return file.write(QString("%1%2\n").arg(row_count_str).arg(str).toUtf8());
}

QStringList Logs_Model::cutMsg(const QString& str)
{
	try
	{
		QStringList ret_list;
		QString msg_str = "";
		int line_counter = 0;
		foreach(QString str, str.split('\n'))
		{
			msg_str += "\n"+str;
			if(++line_counter == max_prot_rows)
			{
				ret_list.push_back(msg_str);
				line_counter = 0;
				msg_str.clear();
			}
		}
		if(!msg_str.isEmpty())
			ret_list.push_back(msg_str);

		return ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::cutMsg()");
	return QStringList();
}

void Logs_Model::addProtocol(QString value)
{
	try
	{
		////Trace T(QString("Logs_Model::addProtocol value %1").arg(value).toStdString());
		QString tmp_str = value;
		QRegExp reg("[0-9]{2,}\\:[0-9]{2,}\\:[0-9]{2,}");
		if (tmp_str.contains(reg))
		{
			int tmp_index = tmp_str.indexOf(" ");
			tmp_str = tmp_str.mid(tmp_index);
		}
#if _MSC_VER > 1800
		protocol_mutex.lock();
		protocol_msg_vector.push_back(MsgFromProtocolDB(QDateTime::currentMSecsSinceEpoch(), tmp_str));
		protocol_mutex.unlock();
#endif
		QString padding_str = QString().fill(' ', padding);
		if(value.count("\n") > max_prot_rows)
		{
			QStringList msg_parts = cutMsg(value);
			int i = 1;
			
			protocolsModel->showStr(QString("%1 Сообщение превысило допустимое количество строк и было разбито на части. %2").arg(padding_str).arg(msg_parts.first()));
			protocolsModel->writeStr(value);
			for(QStringList::iterator itr(msg_parts.begin() + 1), end(msg_parts.end()); itr != end; ++itr)
			{
				QString tmp_str = QString("%1 Часть № %2%3").arg(padding_str).arg(++i).arg(*itr);
				
				protocolsModel->showStr(tmp_str);
				if(save_for_iok)
					iok_data_list.push_back(tmp_str);
			}
		}
		else
		{
			QString tmp_str = padding_str + value;
			protocolsModel->showStr(tmp_str);
			protocolsModel->writeStr(tmp_str);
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
		////Trace T("Logs_Model::makeDefaultFilterSettings");
		QVariantList status_list;
		status_list.push_back(true);
		settings->setValue("СЧБИ", status_list);
		settings->sync();
	}
	CATCH_EXCEPTION("Logs_Model::makeDefaultFilterSettings()");
}

QStringList Logs_Model::getFiltersNames(ClientDB::TABLES table)
{
	try
	{

		QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, QString("SELECT * FROM %1;")
			.arg(db_th.db.getTableName(table)));
		QSqlRecord rec = squery.record();
		QStringList ret_list;
		int ind = rec.indexOf("filter");
		while(squery.next())
			ret_list.push_back(squery.value(ind).toString());

		return ret_list;
	}
	CATCH_EXCEPTION("Logs_Model::getFiltersNames()");
	return QStringList();
}

QVariantList Logs_Model::getFilterValue(QString name)
{
	try
	{
		QVariantList ret_list;
		QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, QString("SELECT state FROM %1 WHERE filter = '%2';")
			.arg(db_th.db.getTableName(ClientDB::OP_FILTERS)).arg(name));
		QSqlRecord rec = squery.record();
		if(squery.next())
		{
			QString str_state = squery.value(0).toString();
			for(QString::iterator itr(str_state.begin()), end(str_state.end()); itr != end; ++itr)
				ret_list.push_back(itr->digitValue());
		}
		////Trace T(QString("Logs_Model::getFilterValue name %1").arg(name).toStdString());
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

		QString db_table = db_th.db.getTableName(ClientDB::OP_CH_FILTERS);
		////Trace T(QString("Logs_Model::addChosenFilter name %1").arg(name).toStdString());
		QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, QString("SELECT filter FROM %1 WHERE filter = '%2';").arg(db_table).arg(name));

		if(squery.next())
			return;

		db_th.db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES (NULL, '%2');").arg(db_table).arg(name));
		emit filterChosenChanged(name, Qt::Checked);
	}
	CATCH_EXCEPTION("Logs_Model::addChosenFilter()");
}

void Logs_Model::removeChosenFilter(QString name)
{
	try
	{
		if(name.isEmpty())
			return;

		QString db_table = db_th.db.getTableName(ClientDB::OP_CH_FILTERS);
		QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, QString("SELECT filter FROM %1 WHERE filter = '%2';").arg(db_table).arg(name));

		if(!squery.next())
			return;

		////Trace T(QString("Logs_Model::removeChosenFilter name %1").arg(name).toStdString());
		db_th.db.query(ClientDB::OPTIONS, QString("DELETE FROM %1 WHERE filter = '%2';").arg(db_table).arg(name));

		emit filterChosenChanged(name, Qt::Unchecked);
	}
	CATCH_EXCEPTION("Logs_Model::removeChosenFilter()");
}

void Logs_Model::setFilterValueToSettings(QString full_name, QVariant value)
{
	try
	{
		////Trace T(QString("Logs_Model::setFilterValueToSettings cut_name %1 full_name %2 value %3").arg(cut_name).arg(full_name).arg(instruments::QVariantToString(value, false)).toStdString());
		if(full_name.isEmpty())
			return;

		QVariantList state_list = value.toList();
		QString state_str = "";
		for(auto itr(state_list.begin()), end(state_list.end()); itr != end; ++ itr)
			state_str += QString::number(itr->toInt());
		
		db_th.db.query(ClientDB::OPTIONS, QString("DELETE FROM %1 WHERE filter = '%2';")
			.arg(db_th.db.getTableName(ClientDB::OP_FILTERS)).arg(full_name));

		db_th.db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES ('%2', '%3');")
			.arg(db_th.db.getTableName(ClientDB::OP_FILTERS)).arg(full_name).arg(state_str));
	}
	CATCH_EXCEPTION("Logs_Model::setFilterValueToSettings()");
}

void Logs_Model::removeFilterFromSettings(QString key)
{
	try
	{
		////Trace T(QString("Logs_Model::removeFilterFromSettings cut_name %1 key %2").arg(cut_name).arg(key).toStdString());
		QStringList tmp_list = getFiltersNames(ClientDB::OP_CH_FILTERS);
		if(tmp_list.contains(key))
			removeChosenFilter(key);

		db_th.db.query(ClientDB::OPTIONS, QString("DELETE FROM %1 WHERE filter = '%2';")
			.arg(db_th.db.getTableName(ClientDB::OP_FILTERS)).arg(key));
	}
	CATCH_EXCEPTION("Logs_Model::removeFilterFromSettings()");
}

void Logs_Model::setPause(bool pause)
{
	try
	{
		////Trace T(QString("Logs_Model::setPause pause %1").arg(pause).toStdString());
		journalModel->setPause(pause);
		protocolsModel->setPause(pause);
		frameModel->setPause(pause);
	}
	CATCH_EXCEPTION("Logs_Model::setPause()");
}

QStringList Logs_Model::getWordParams(int addr, int sub_addr, int word_num, int word)
{
	return monLogsThread.getWordParams(addr, sub_addr, word_num, word);
}

void Logs_Model::statusChangeToFile(const QString& time)
{
	try
	{
		////Trace T(QString("Logs_Model::statusChangeToFile time %1").arg(time).toStdString());
		status_file.write(QString("\n%1_%2 %3 %4")
			.arg(QDate::currentDate().toString("yyyy.MM.dd"))
			.arg(time.isEmpty() ? QTime::currentTime().toString("HH:mm:ss") : time)
			.arg(MKPASTATE::Instance().getStates())
			.arg(MKPASTATE::Instance().getIbepState())
		.toUtf8());
	}
	CATCH_EXCEPTION("Logs_Model::statusChangeToFile()");
}


void Logs_Model::Init()
{	
	try
	{
		connect(&db_th.db, SIGNAL(errorMsg(QString)), this, SLOT(addProtocol(QString)));
		
		setFJFilesToDB(journalModel->getFileName(), JOURNAL);
		setFJFilesToDB(protocolsModel->getFileName(), PROTOCOL);
	}
	CATCH_EXCEPTION("Logs_Model::Init()");
}

void Logs_Model::updateLogOptions()
{
	quint16 flags = 0;
	if(op->get(ClientOptions::LN_OK_WORD_WRAP).toBool())
		flags |= MsgCatcher::WORD_WRAP;
	if(op->get(ClientOptions::LN_OK_SHOW).toBool())
		flags |= MsgCatcher::DECODE_OK;
	if(op->get(ClientOptions::LN_OK_SHOW_NAME).toBool())
		flags |= MsgCatcher::SHOW_OK_NAME;
	if(show_mko_logs)
		flags |= MsgCatcher::SHOW_LOGS;
	QMetaObject::invokeMethod(&monLogsThread, "updateLogOptions", Q_ARG(quint16, flags));
}

void Logs_Model::setOptions(ClientOptions* options)
{
	try
	{
		////Trace T("Logs_Model::setOptions");
		op = options;

		makeOutPutFiles();
		log_to_db = op->get(ClientOptions::LN_LOG_DB).toBool();
		setShowMKOLOgsFlag(op->get(ClientOptions::LN_MKO_MSG_SHOW).toBool());
		if(log_to_db)
			db_th.start();

		journalModel->setMaxRowCount(op->get(ClientOptions::SYS_MAX_VISIBLE_ROWS).toInt());
		journalModel->setLimitVirtualRows(op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		journalModel->setVisibleMaxRowCount(op->get(ClientOptions::LN_SHOW_PJ_ROWS_MAX).toInt());
		protocolsModel->setMaxRowCount(op->get(ClientOptions::SYS_MAX_VISIBLE_ROWS).toInt());
		protocolsModel->setLimitVirtualRows(op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		protocolsModel->setVisibleMaxRowCount(op->get(ClientOptions::LN_SHOW_PJ_ROWS_MAX).toInt());
		frameModel->setMaxRowCount(op->get(ClientOptions::SYS_MAX_VISIBLE_ROWS).toInt());
		frameModel->setLimitVirtualRows(op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt());
		frameModel->setVisibleMaxRowCount(op->get(ClientOptions::LN_SHOW_PJ_ROWS_MAX).toInt());
	}
	CATCH_EXCEPTION("Logs_Model::setOptions()");
}

void Logs_Model::clientCatcherError(QString err, bool add_to_protocol)
{
	QFile errors_file(QCoreApplication::applicationDirPath() + "/client_errors.txt");
	QString str_err = QString("\n%1 %2").arg(instruments::getCurDT()).arg(err);
	if(errors_file.open(QIODevice::Append | QIODevice::Text))
		errors_file.write(str_err.toUtf8());

	if(add_to_protocol)
		addProtocol("В программе возникла ошибка: " + str_err);

	errors_file.close();
	/*if(!consoleMode)
		showError(str_err);*/

	/*QMessageBox msg;
	msg.setIcon(QMessageBox::Information);
	msg.setWindowTitle("Ошибка"); 
	msg.setText(err);
	msg.exec();*/
}

QList<DBFileInfo> Logs_Model::getDBFiles(QString condition)
{
	try
	{
		return db_th.db.getFiles(QString("SELECT * FROM %1 %2;")
			.arg(db_th.db.getTableName(ClientDB::A_FILES)).arg(condition));
	}
	CATCH_EXCEPTION("Logs_Model::getDBFiles()");
	return QList<DBFileInfo>();
}

void Logs_Model::showError(QString err_msg)
{
	//addProtocol(err_msg);
	//Trace T(QString("Logs_Model::showError err_msg %1").arg(err_msg).toStdString());
	//static QTextCodec* codec = QTextCodec::codecForName("CP1251");
	//MessageBoxA(NULL, codec->fromUnicode(err_msg + ".\nОбратитесь к разработчику!"), codec->fromUnicode("В программе возникла ошибка"), MB_ICONERROR);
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
#if _MSC_VER > 1800
	protocol_mutex.lock();
	std::vector<MsgFromProtocolDB> tmp_msg;
	tmp_msg.swap(protocol_msg_vector);
	protocol_mutex.unlock();
	if (!tmp_msg.empty())
		emit hasProtocolDbData(tmp_msg);
#endif

	journalModel->updateStrs();
	protocolsModel->updateStrs();
	frameModel->updateStrs();
}

QStringList Logs_Model::getFJFilesFromDB(Logs_Model::fileTypes type)
{
	try
	{
		QSqlQuery q = db_th.db.query(ClientDB::ARCHIVE, QString("SELECT * FROM %1 WHERE type = '%2';").arg(db_th.db.getTableName(ClientDB::A_PJ_FILES)).arg((type == PROTOCOL) ? "П" : "Ж"));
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
		db_th.db.query(ClientDB::ARCHIVE, QString("INSERT INTO %1 VALUES ('%2', '%3');").arg(db_th.db.getTableName(ClientDB::A_PJ_FILES)).arg(f_name).arg((type == PROTOCOL) ? "П" : "Ж"));
	}
	CATCH_EXCEPTION("Logs_Model::setFJFilesToDB");
}

QSqlQuery Logs_Model::queryToDB(ClientDB::DBS db_ind, QString query)
{
	return db_th.db.query(db_ind, query);
}

void Logs_Model::delFileArchiveTable(QString fname)
{
	db_th.db.query(ClientDB::ARCHIVE, QString("DELETE FROM %1 WHERE fname = '%2';").arg(db_th.db.getTableName(ClientDB::A_PJ_FILES)).arg(fname));
}


void Logs_Model::setIokFlag(bool iok_flag)
{
	save_for_iok = iok_flag;
	iok_data_list.clear();
}

QString Logs_Model::getDevName(int addr, int sub_addr)
{
	return monLogsThread.getDevName(addr, sub_addr);
}

void Logs_Model::updateDBOption(int ind, QVariant val, QString desc)
{
	QString tb_name = db_th.db.getTableName(ClientDB::OP_OPTIONS);
	QString res = instruments::QVariantToString(val, false);
	if(res.isEmpty())
		res = "\"\"";
	db_th.db.query(ClientDB::OPTIONS, QString("UPDATE %1 SET val = %2 WHERE key = %3;").arg(tb_name).arg(res).arg(ind));
}

QVariant Logs_Model::optionFromDB(int ind)
{
	QString str_query = QString("SELECT * FROM %1 WHERE key = %2;").arg(db_th.db.getTableName(ClientDB::OP_OPTIONS)).arg(ind);
	QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, str_query);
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
	QString str_query = QString("SELECT * FROM %1 WHERE key = %2;").arg(db_th.db.getTableName(ClientDB::OP_OPTIONS)).arg(ind);
	QSqlQuery squery = db_th.db.query(ClientDB::OPTIONS, str_query);
	return squery.next();
}

void Logs_Model::insertOptionToDB(int ind, QVariant val, QString desc)
{
	QString tb_name = db_th.db.getTableName(ClientDB::OP_OPTIONS);
	db_th.db.query(ClientDB::OPTIONS, QString("INSERT INTO %1 VALUES (%2, %3, '%4');").arg(tb_name).arg(ind).arg(instruments::QVariantToString(val, false)).arg(desc));
}

QString Logs_Model::getDbTableName(ClientDB::TABLES table)
{
	return db_th.db.getTableName(table);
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

void Logs_Model::processDecodedMsg(QString& show_str, QString& write_str, MsgJournalInfoForDB& db_msg_data, bool& need_show_str)
{
		db_msg_data.offset_b = journalModel->getFilePos();//позиция до записи сообщения
		if(need_show_str)
		{
			if(show_str.count('\n') > max_prot_rows)
			{
				QStringList msg_parts = cutMsg(show_str);
				int i = 1;
				journalModel->showStr(QString("Сообщение превысило допустимое количество строк и было разбито на части.\n" + *msg_parts.begin()));
				journalModel->writeStr(write_str);//в файл пишется одной частью
				for(QStringList::iterator itr(msg_parts.begin() + 1), end(msg_parts.end()); itr != end; ++itr)
					journalModel->showStr(QString("Часть № %1%2").arg(++i).arg(*itr));
			}
			else
			{
				journalModel->showStr(show_str);
				journalModel->writeStr(write_str);
			}
		}
		else
			journalModel->writeStr(write_str, true);//в файл пишеться одной частью независимо от разбиения

		db_msg_data.offset_e = journalModel->getFilePos();//позиция после записи сообщения
		if(log_to_db)
			emit addJournalMsg(db_msg_data);
}

int Logs_Model::connectToMotinor()
{
	return monLogsThread.connectToMonitor();
}

void Logs_Model::updateDocs(QString new_docs)
{
	mon_docs = new_docs;
}

bool Logs_Model::monitorContains(const QString& str, bool is_property)
{
	return mon_docs.contains(is_property ? QString("object->property(\"%1\")").arg(str) : str);
}

void Logs_Model::showCHECKSUM()
{
	QString str = "";
	static QStringList names = QStringList() << "comapp" << "common" << "kpa_mch2" << "ASN_Serv" << "MBK07" << "client";
	QFile file(QCoreApplication::applicationDirPath() + "/CHECKSUM.txt");
	if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return addProtocol("Ошибка при открытии файла с контрольной суммой");

	QStringList lines = QString(file.readAll()).split('\n');
	file.close();

	foreach(const QString& line, lines)
	{
		bool contains = false;
		foreach(const QString& str, names)
			if(contains = line.contains(str))
				break;

		if(contains)
			str += "\n" + line;
	}
	
	addProtocol("Контрольные суммы:" + str);
}
