#include "logs_model.h"
#include "../MKPA_state.h"


Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),addedLogsCount(0),
										addedProtocolsCount(0),limitVirtualRows(1000),
										paused(false),protocol_global_row_count(0),
										filters_settings(QCoreApplication::applicationDirPath()+"/filter_settings.ini",QSettings::IniFormat),
										log_global_row_count(0),

										start_date_time(QDateTime::currentDateTime())

{
	DeviceMsgReader device_msg_reader;
	
	db  = new DBMClass(dynamic_cast<QObject*>(this));
	db_addr = db->getGlobalAddr();

	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/devices_msg.xml"))
		msg_decoding_mask = device_msg_reader.getDevicesMsg();
	
	QString cur_dt_str = start_date_time.toString("yyyy.MM.dd_HH.mm.ss.txt");

	QDir appDir(QCoreApplication::applicationDirPath());
	QString st_log_dir = QString("%1/%2").arg(QCoreApplication::applicationDirPath()).arg(instruments::getStatusLogDir());
	if(!appDir.exists(st_log_dir))
		appDir.mkpath(st_log_dir);
	status_file = new QFile(QString("%1/%2_statusLog.txt").arg(st_log_dir).arg(start_date_time.date().toString("yyyy.MM.dd")));
	status_file->open(QIODevice::Append | QIODevice::Text);

	if(!appDir.exists(instruments::logsPath()))
		appDir.mkpath(instruments::logsPath());
	
	log_file = new QFile(QString("%1/%2/Журнал %3").arg(appDir.path()).arg(instruments::logsPath()).arg(cur_dt_str));
	log_file->open(QIODevice::Append | QIODevice::Text);

	protocol_file = new QFile(QString("%1/%2/Протокол %3").arg(appDir.path()).arg(instruments::logsPath()).arg(cur_dt_str));
	protocol_file->open(QIODevice::Append | QIODevice::Text);

	protocolType = true;

	filters_settings.setIniCodec("UTF-8");
	if(!QFile::exists(filters_settings.fileName()))
		makeDefaultFilterSettings(filters_settings);

	timer = new QTimer(this);

	connect(timer,SIGNAL(timeout()),this,SLOT(saveLogsToFile()));
	connect(timer,SIGNAL(timeout()),this,SLOT(saveProtocolsToFile()));

	timer->setInterval(30000);
	timer->start();
};

int Logs_Model::rowCount(const QModelIndex &parent) const
{
	if(paused)
		return protocolType ? pause_protocols.count() : pause_logs.count();
	else
		return protocolType ? protocols.count() : logs.count();
}

QVariant Logs_Model::data(const QModelIndex &index, int role) const
{
	if(role != Qt::DisplayRole)
		return QVariant();
	
	if(paused)
		return protocolType ? pause_protocols.at(index.row()) : pause_logs.at(index.row());
	else
		return protocolType ? protocols.at(index.row()) : logs.at(index.row());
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

void Logs_Model::addLog(const QString& value)
{
	pause_mutex.lock();

	if(!paused)
		emit layoutAboutToBeChanged();

	log_global_row_count++;
	addedLogsCount++;
	QString tmp_str(QString::number(log_global_row_count)+":  ");
	log_file->write(QString("\n"+tmp_str+value).toLocal8Bit());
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
					QString decode_str = decodeSrvWord(addr,sub_addr,i,word);
					if(decode_str.isEmpty())
						tmp_str += QString(" 0x") +QString("%1").arg(word,4,16,QChar('0')).toUpper();
					else
						tmp_str += QString("\n0x")+QString("%1").arg(word,4,16,QChar('0')).arg(decode_str).toUpper()+QString(" - %2;");
				}
			}
		}
		else
			tmp_str += itr->toString();
		log_file->write(QString("\n" + tmp_str).toLocal8Bit());
		if(addedLogsCount == limitVirtualRows)
		{
			addedLogsCount = 0;
			saveLogsToFile();
		}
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
	protocol_file->write(QString("\n"+tmp_str+value).toLocal8Bit());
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

	if(protocolType)
	{	
		saveProtocolsToFile();
		protocols.clear();
	}
	else
	{
		saveLogsToFile();
		logs.clear();
	}

	emit layoutChanged();
}

void Logs_Model::setProtocolType(bool enable)
{
	emit layoutAboutToBeChanged();
	protocolType = enable;
	emit layoutChanged();
	emit typeChanged(enable);
}
bool Logs_Model::getProtocolType()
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
}

QString Logs_Model::decodeSrvWord(int addr, int sub_addr, int word_num, int word)
{
	if(msg_decoding_mask.isEmpty())
		return "";

	QString ret_str="";
	QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask[addr][sub_addr][word_num];
	std::bitset<16> bit_word(word);
	for(QVector<BitStrVal>::iterator i = bit_str_vals_map.begin(); i != bit_str_vals_map.end(); ++i)
	{
		int key_val = 0;
		for(int j = i->getStartBitNum(); j<(i->getStartBitNum() + i->getBitsCount()); ++j)
		{		
			key_val <<= 1;
			key_val |= (int)bit_word[j];
		}
		ret_str += (i->getStrVal(key_val)+"; ");
	}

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
/*
//////////////////////////////////////////////////////////////////Структура ДБ//////////////////////////////////////////////////////////////////
	3 таблицы: 
		1) logs (таблица журналов)
		2) protocols (таблица протоколов)
		3) device_status (таблица состояний устройств)
	
	Поля таблиц одинаковы:
		1) datetime (дата/время)
		2) fileName (имя файла)
		3) host (сетевой адрес компьютера, сделавшего запись в БД о файле) // для копирования файла на другие машины
		4) protInternalPath (внутренний адрес компьютера, сделавшего запись в БД о файле) // для копирования файла на другие машины
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
*/
/*void Logs_Model::makeStartDBRecords()
{
	makeNewDBRecord(instruments::getLogColName(),log_file->fileName(),instruments::logsPath(),start_date_time);
	makeNewDBRecord(instruments::getProtColName(),protocol_file->fileName(),instruments::logsPath(),start_date_time);
	makeNewDBRecord(instruments::getDVSColName(),status_file->fileName(),instruments::getStatusLogDir(),start_date_time);
}*/

void Logs_Model::statusChangeToFile(const QString& time)
{
	QString str = MKPASTATE::Instance().getStates();
	
	/*for(int i=0;i<MKPASTATE::Instance().rowCount(QModelIndex());i++)
		str += QString("%1=%2|").arg(MKPASTATE::Instance().data(MKPASTATE::Instance().index(i, 0), 0).toString()).
								 arg(MKPASTATE::Instance().data(MKPASTATE::Instance().index(i, 1), 0).toString());
			
	str.chop(1);*/
	QTextStream out(status_file);
	out << QString("Дата: %1; Время: %2\n %3\n").arg(QDate::currentDate().toString("dd.MM.yyyy")).arg(time).arg(str);
}