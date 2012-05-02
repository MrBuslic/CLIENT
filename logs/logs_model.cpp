#include "logs_model.h"
#include "../MKPA_state.h"

Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),addedLogsCount(0),
										addedProtocolsCount(0),
										paused(false),protocol_global_row_count(0),
										filters_settings(QCoreApplication::applicationDirPath()+"/filter_settings.ini",QSettings::IniFormat),
										log_global_row_count(0), 
										protocolType(PROTOCOLS),
										start_date_time(QDateTime::currentDateTime()),
										consoleMode(false)

{
	DeviceMsgReader device_msg_reader;
	
	db  = new DBMClass(dynamic_cast<QObject*>(this));

	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/devices_msg.xml"))
		msg_decoding_mask = device_msg_reader.getDevicesMsg();

	filters_settings.setIniCodec("UTF-8");
	if(!QFile::exists(filters_settings.fileName()))
		makeDefaultFilterSettings(filters_settings);

	timer = new QTimer(this);
};
Logs_Model::~Logs_Model()
{
	timer->stop();
	delete timer;

	saveLogsToFile();
	log_file->close();
	delete log_file;

	saveProtocolsToFile();
	protocol_file->close();
	delete protocol_file;

	status_file->close();
	delete status_file;

	delete db;

	if(consoleMode)
	{
		test_file->close();
		delete test_file;
	}
};
void Logs_Model::makeOutPutFiles()
{
	QString cur_dt_str = start_date_time.toString("yyyy.MM.dd_HH.mm.ss");

	QDir appDir(QCoreApplication::applicationDirPath());
	QString dv_dir = instruments::fullPath(op->get(ClientOptions::DV_STATUS).toString());
	
	if(!appDir.exists(dv_dir))
		appDir.mkpath(dv_dir);

	status_file = new QFile(QString("%1/%2%3").arg(dv_dir).arg(start_date_time.date().toString("yyyy.MM.dd"))
														  .arg("_statusLog.txt"));

	status_file->open(QIODevice::Append | QIODevice::Text);

	QString log_path = instruments::fullPath(op->get(ClientOptions::LOGS).toString());
	if(!appDir.exists(log_path))
		appDir.mkpath(log_path);
	
	log_file = new QFile(QString("%1/Журнал %2.txt").arg(log_path).arg(cur_dt_str));

	log_file->open(QIODevice::Append | QIODevice::Text);

	protocol_file = new QFile(QString("%1/Протокол %2.txt").arg(log_path).arg(cur_dt_str));

	protocol_file->open(QIODevice::Append | QIODevice::Text);
	
	test_path = QString("%1/Тестовые запуски/%2").arg(appDir.path()).arg(cur_dt_str);

	limitVirtualRows = op->get(ClientOptions::SYS_LIMIT_VIRTUAL_ROWS).toInt();

	connect(timer, SIGNAL(timeout()), this, SLOT(saveLogsToFile()));
	connect(timer, SIGNAL(timeout()), this, SLOT(saveProtocolsToFile()));
	
	timer->setInterval(op->get(ClientOptions::SYS_WRITE_LOG_DEL).toInt());
	timer->start();
}
int Logs_Model::rowCount(const QModelIndex &parent) const
{
	if(paused)
		return (protocolType == PROTOCOLS) ? pause_protocols.count() : pause_logs.count();
	else
		return (protocolType == PROTOCOLS) ? protocols.count() : logs.count();
}

QVariant Logs_Model::data(const QModelIndex &index, int role) const
{
	if(role != Qt::DisplayRole)
		return QVariant();
	
	if(paused)
		return (protocolType == PROTOCOLS) ? pause_protocols.at(index.row()) : pause_logs.at(index.row());
	else
		return (protocolType == PROTOCOLS) ? protocols.at(index.row()) : logs.at(index.row());
}

void Logs_Model::saveLogsToFile()
{
	mutex.lock();
	log_file->close();
	log_file->open(QIODevice::Append | QIODevice::Text);
	mutex.unlock();
}
void Logs_Model::saveProtocolsToFile()
{
	mutex.lock();
	protocol_file->close();
	protocol_file->open(QIODevice::Append | QIODevice::Text);
	mutex.unlock();
}
void Logs_Model::setConsoleMode(bool enable)
{
	consoleMode = enable;
	if(enable)
	{
		QDir appDir(QCoreApplication::applicationDirPath());
		if(!appDir.exists(test_path))	
			appDir.mkpath(test_path);
			
		test_file = new QFile(QString("%1/Запуск.txt").arg(test_path));
	 	test_file->open(QIODevice::Append | QIODevice::Text);
	}
	else
		test_file->close();
}
void Logs_Model::strToTestFile(QString str)
{
	if(consoleMode)
	{
		QTextStream out(test_file);
		out << str+"\n";
	}
}
void Logs_Model::addLog(const QString& value)
{
	pause_mutex.lock();

	if(!paused)
		emit layoutAboutToBeChanged();

	log_global_row_count++;
	addedLogsCount++;
	QString tmp_str(QString::number(log_global_row_count)+":  ");
	log_file->write(QString(tmp_str+value+"\n").toUtf8());
	if(addedLogsCount==limitVirtualRows)
	{
		addedLogsCount =0;
		saveLogsToFile();
	}
	logs.append(tmp_str+value);
	if(logs.count()>limitVirtualRows)
		logs.removeFirst();
	
	if(!paused)
		emit layoutChanged();

	pause_mutex.unlock();
}

void Logs_Model::addLogList(QVariantList message_list)
{
	pause_mutex.lock();

	if(!paused)
		emit layoutAboutToBeChanged();
	for (QVariantList::iterator itr = message_list.begin(); itr != message_list.end(); itr++)
	{
		bool ok_word_wrap = op->get(ClientOptions::GR_OK_WORD_WRAP).toBool();
		log_global_row_count++;
		addedLogsCount++;
		QString tmp_str(QString::number(log_global_row_count) + ":  ");
		if(itr->canConvert<QVariantList>())
		{
			QVariantList tmp_vals = itr->toList();
			tmp_str += tmp_vals[0].toString();
			int addr = tmp_vals[1].toInt();
			int sub_addr = tmp_vals[2].toInt();
			if(tmp_vals[3].canConvert<QVariantList>())
			{
				QVariantList tmp_words_list = tmp_vals[3].toList();

				for(int i = 0; i< tmp_words_list.count(); ++i)
				{
					int word = tmp_words_list[i].toInt();
					QString decode_str = decodeSrvWord(addr,sub_addr,i,word,ok_word_wrap);
					if(decode_str.isEmpty())
						tmp_str += QString(" 0x") +QString("%1").arg(word,4,16,QChar('0')).toUpper();
					else
						tmp_str += QString("\n0x")+QString("%1").arg(word,4,16,QChar('0')).toUpper()+QString(" - %1;").arg(decode_str);
				}
			}
		}
		else
			tmp_str += itr->toString();
		log_file->write(QString(tmp_str+"\n").toUtf8());
		if(addedLogsCount == limitVirtualRows)
		{
			addedLogsCount = 0;
			saveLogsToFile();
		}
		/*QStringList need_add_list = tmp_str.split("\n");
		for(int i = 0; i < need_add_list.count(); ++i)
			need_add_list[i] = QString("%1: %2").arg(++log_global_row_count).arg(need_add_list[i]);
		logs.append(need_add_list);*/
		logs.append(tmp_str);
		if(logs.count() > limitVirtualRows)
			logs.removeFirst();
	}
	if(!paused)
		emit layoutChanged();

	pause_mutex.unlock();
}

void Logs_Model::addProtocol(const QString& value)
{
	pause_mutex.lock();

	if(!paused)
		emit layoutAboutToBeChanged();

	protocol_global_row_count++;
	QString tmp_str(QString::number(protocol_global_row_count)+":  ");
	addedProtocolsCount++;
	QString line = QString("%1%2\n").arg(tmp_str).arg(value);
	if(consoleMode)
		LOGSMODEL::Instance().strToTestFile(line);
	protocol_file->write(line.toUtf8());
	if(addedProtocolsCount==limitVirtualRows)
	{
		addedProtocolsCount = 0;
		saveProtocolsToFile();
	}
	protocols.append(tmp_str+value);

	if(protocols.count()>limitVirtualRows)
		protocols.removeFirst();
	
	if(!paused)
		emit layoutChanged();

	emit protocolsLineAdded(value);

	pause_mutex.unlock();

}
//Функция создания настроек фильтра по умолчанию
void Logs_Model::makeDefaultFilterSettings(QSettings& settings)
{
	QVariantList status_list;
	status_list.push_back(true);
	settings.setValue("СЧБИ", status_list);
	settings.sync();
}


//Функция возвращает настройки
const QSettings& Logs_Model::getFilterSettings() const
{
	return filters_settings;
}
void Logs_Model::setFilterValueToSettings(QString key, QVariant value)
{
	filters_settings.setValue(key,value);
	filters_settings.sync();
}
void Logs_Model::removeFilterFromSettings(QString key)
{
	filters_settings.remove(key);
	filters_settings.sync();
}

//Функция задания настроек
void Logs_Model::setFilterSettings(const QVariantMap& _filters)
{
	filters_settings.clear();

	for(QVariantMap::iterator i=_filters.begin(); i!=_filters.end(); ++i)
		filters_settings.setValue(i.key(), i.value());

	filters_settings.sync();
}

//Функция очистки сообщений
void Logs_Model::clearLogs()
{
	emit layoutAboutToBeChanged(); 

	if(protocolType == PROTOCOLS)
	{	
		if(paused)
			 pause_protocols.clear();
		else
		{
			saveProtocolsToFile();
			protocols.clear();
		}
	}
	else
	{
		if(paused)
			 pause_logs.clear();
		else
		{
			saveLogsToFile();
			logs.clear();
		}
	}

	emit layoutChanged();
}

void Logs_Model::setProtocolType(int prot_type)
{
	emit layoutAboutToBeChanged();
	protocolType = (prot_type == PROTOCOLS) ? PROTOCOLS : LOGS;
	emit layoutChanged();
	emit typeChanged(prot_type);
}
int Logs_Model::getProtocolType()
{
	return protocolType;
}
void Logs_Model::setPause(bool _paused)
{
	pause_mutex.lock();

	paused = _paused;
	pause_logs.clear();
	pause_protocols.clear();
	pause_logs = logs;
	pause_protocols = protocols;

	pause_mutex.unlock();
	if(!paused)
		emit layoutChanged();
}

QString Logs_Model::decodeSrvWord(int addr, int sub_addr, int word_num, int word, bool word_wrap)
{
	if(msg_decoding_mask.isEmpty())
		return "";

	QString ret_str="";
	QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask[addr][sub_addr][word_num];
	std::bitset<16> bit_word(word);
	for(QVector<BitStrVal>::iterator i = bit_str_vals_map.begin(); i != bit_str_vals_map.end(); ++i)
	{
		int key_val = 0;
		int max_val = (i->getStartBitNum() + i->getBitsCount());
		if(max_val > 16)
			return (ret_str += QString("Ошибка выход за пределы слова (номер бита %1 количество бит под значение %2)").arg(i->getStartBitNum()).arg(i->getBitsCount()));

		for(int j = i->getStartBitNum(); j < max_val; ++j)
		{		
			key_val <<= 1;
			key_val |= (int)bit_word[j];
		}
		QString str_val = i->getStrVal(key_val);
		if(!str_val.isEmpty())
			ret_str += QString("%1%2;").arg(str_val).arg(word_wrap ? "\n" : "");
	}
	ret_str.chop(1);

	return ret_str;
}


void Logs_Model::makeNewDBRecord(QString col, QString fname, QString in_path, QDateTime dt)
{	
	
	if(db->hasCollection(col))
	{
		db->insertData(col,QString("{datetime:\"%1\",fileName:\"%2\",host:\"%3\",protInternalPath:\"%4\"}")
							.arg(dt.toString("yyyy.MM.dd_HH.mm.ss"))
							.arg(fname)
							.arg(getDBAddress())
							.arg(in_path)
						  );
	}
}

void Logs_Model::statusChangeToFile(const QString& time)
{
	QTextStream out(status_file);
	out << QString("Дата: %1; Время: %2\n %3\n").arg(QDate::currentDate().toString("dd.MM.yyyy")).arg(time).arg(MKPASTATE::Instance().getStates());
}

void Logs_Model::Init(QStringList db_servers)
{	
	if(db->connectToDB(col_name, op->get(ClientOptions::DB_NAME).toString(), db_servers))//todo Параметры в настроечный файл
	{
		if(!db->hasCollection(col_name))
			db->createCollection(col_name);
		db->checkFiles(col_name);
	}
}

void Logs_Model::setOptions(ClientOptions* options)
{
	op = options;
	makeOutPutFiles();
	col_name = op->get(ClientOptions::DB_COL_NAME).toString();
	db->setOptions(op->get(ClientOptions::DB_PATH).toString(), 
					op->get(ClientOptions::DB_APP_PATH).toString(), 
					op->get(ClientOptions::DB_PORT).toInt(),
					op->get(ClientOptions::PROTOCOLS).toString(),
					op->get(ClientOptions::LOGS).toString(),
					op->get(ClientOptions::DV_STATUS).toString());
	db_addr = db->getGlobalAddr();
}

