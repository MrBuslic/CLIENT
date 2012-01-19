#include "logs_model.h"

Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),addedLogsCount(0),
										addedProtocolsCount(0),limitVirtualRows(1000),
										paused(false),protocol_global_row_count(0),
										log_global_row_count(0)
{
	db = new DBMClass;
	mutex = new QMutex();
	chng_type_mutex = new QMutex();
	
	DeviceMsgReader device_msg_reader;
	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/devices_msg.xml"))
		msg_decoding_mask = device_msg_reader.getDevicesMsg();

	path_settings = new QSettings(QCoreApplication::applicationDirPath()+"/path_settings.ini",QSettings::IniFormat,this);
	path_settings->setIniCodec("UTF-8");
	path_settings->setValue("ИОК", QCoreApplication::applicationDirPath()+"/processes");
	path_settings->setValue("ДИАЛОГ", QCoreApplication::applicationDirPath()+"/processes");
	path_settings->sync();

	QString fileName = QCoreApplication::applicationDirPath()+"/filter_settings.ini";
	QString cur_dt_str = QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss.txt");

	QDir appDir(QCoreApplication::applicationDirPath());
	QString logDirName = "Журнал и Протокол";
	if(!appDir.exists(logDirName))
		appDir.mkdir(logDirName);
	log_file = new QFile(appDir.path()+"/"+logDirName+"/"+"Журнал "+cur_dt_str);
	log_file->open(QIODevice::Append | QIODevice::Text);
	protocol_file = new QFile(appDir.path()+"/"+logDirName+"/"+"Протокол "+cur_dt_str);
	protocol_file->open(QIODevice::Append | QIODevice::Text);
	protocolType = true;
	filters_settings = new QSettings(fileName,QSettings::IniFormat,this);
	filters_settings->setIniCodec("UTF-8");
	if(!QFile::exists(fileName))
		makeDefaultFilterSettings(filters_settings);
	timer = new QTimer(this);
	connect(timer,SIGNAL(timeout()),this,SLOT(saveLogsToFile()));
	connect(timer,SIGNAL(timeout()),this,SLOT(saveProtocolsToFile()));
	connect(db,SIGNAL(dbError(QString)),this,SLOT(addProtocol(QString)));
	timer->setInterval(30000);
	timer->start();
};

int Logs_Model::rowCount(const QModelIndex &parent) const
{
	chng_type_mutex->lock();
	if(protocolType)
	{
		chng_type_mutex->unlock();
		return protocols.count();
	}
	chng_type_mutex->unlock();
	return logs.count();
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
	mutex->lock();
	log_file->close();
	log_file->open(QIODevice::Append | QIODevice::Text);
	mutex->unlock();
}
void Logs_Model::saveProtocolsToFile()
{
	mutex->lock();
	protocol_file->close();
	protocol_file->open(QIODevice::Append | QIODevice::Text);
	mutex->unlock();
}

void Logs_Model::addLog(const QString& value)
{
	chng_type_mutex->lock();
	if(!paused)
		emit layoutAboutToBeChanged();
	log_global_row_count++;
	addedLogsCount++;
	QString tmp_str(QString::number(log_global_row_count)+":  ");
	log_file->write("\n"+tmp_str.toUtf8()+value.toUtf8());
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
	chng_type_mutex->unlock();
}

void Logs_Model::addLogList(QVariantList message_list)
{
	chng_type_mutex->lock();
	if(!paused)
		emit layoutAboutToBeChanged();
	for (QVariantList::iterator itr = message_list.begin(); itr != message_list.end(); itr++)
	{
		log_global_row_count++;
		addedLogsCount++;
		QString tmp_str(QString::number(log_global_row_count)+":  ");
		if(itr->canConvert<QVariantList>())
		{
			QVariantList tmp_vals = itr->toList();
			tmp_str += tmp_vals[0].toString();
			int addr = tmp_vals[1].toInt();
			int sub_addr = tmp_vals[2].toInt();
			if(tmp_vals[3].canConvert<QVariantList>())
			{
				QVariantList tmp_words_list = tmp_vals[3].toList();

				for(int i =0; i<tmp_words_list.count(); i++)
				{
					int word = tmp_words_list[i].toInt();
					QString decode_str = decodeSrvWord(addr,sub_addr,i,word);
					if(decode_str.isEmpty())
						tmp_str+= "0x"+QString::number(word,16).toUpper()+" ";
					else
						tmp_str+="\n\t0x"+QString::number(word,16).toUpper()+" - "+decode_str+";";
				}
			}
		}
		else
			tmp_str += itr->toString();
		log_file->write("\n"+tmp_str.toUtf8());
		if(addedLogsCount==limitVirtualRows)
		{
			addedLogsCount =0;
			saveLogsToFile();
		}
		logs.append(tmp_str);
		if(logs.count()>limitVirtualRows)
			logs.removeFirst();
	}
	if(!paused)
		emit layoutChanged();
	chng_type_mutex->unlock();
}

void Logs_Model::addProtocol(const QString& value)
{
	chng_type_mutex->lock();
	if(!paused)
		emit layoutAboutToBeChanged();

	protocol_global_row_count++;
	QString tmp_str(QString::number(protocol_global_row_count)+":  ");
	addedProtocolsCount++;
	protocol_file->write("\n"+tmp_str.toUtf8()+value.toUtf8());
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
	chng_type_mutex->unlock();
}
//Функция создания настроек фильтра по умолчанию
void Logs_Model::makeDefaultFilterSettings(QSettings* settings)
{
	QVariantList status_list;
	status_list.push_back(true);
	settings->setValue("СЧБИ", status_list);
	settings->sync();
}


//Функция возвращает настройки
const QSettings* Logs_Model::getFilterSettings() const
{
	return filters_settings;
}
void Logs_Model::setFilterValueToSettings(QString key, QVariant value)
{
	filters_settings->setValue(key,value);
	filters_settings->sync();
}
void Logs_Model::removeFilterFromSettings(QString key)
{
	filters_settings->remove(key);
	filters_settings->sync();
}

//Функция задания настроек
void Logs_Model::setFilterSettings(const QVariantMap& _filters)
{
	filters_settings->clear();
	for(QVariantMap::iterator i=_filters.begin();i!=_filters.end();i++)
		filters_settings->setValue(i.key(),i.value());
	filters_settings->sync();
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
	chng_type_mutex->lock();
	if(!paused)
		emit layoutAboutToBeChanged();
	protocolType = enable;
	if(!paused)
		emit layoutChanged();
	else
		reset();
	chng_type_mutex->unlock();
	emit typeChange();
}
bool Logs_Model::getProtocolType()
{
	return protocolType;
}
void Logs_Model::setPath(QString key, QString path)
{
	path_settings->setValue(key,path);
	path_settings->sync();
}
void Logs_Model::setPause(bool _paused)
{
	paused = _paused;
	pause_logs.clear();
	pause_protocols.clear();
	pause_logs = logs;
	pause_protocols = protocols;
}

QString Logs_Model::decodeSrvWord(int addr, int sub_addr, int word_num, int word)
{
	QString ret_str;
	QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask[addr][sub_addr][word_num];
	std::bitset<16> bit_word(word);
	for(QVector<BitStrVal>::iterator i = bit_str_vals_map.begin(); i != bit_str_vals_map.end();i++)
	{
		int key_val=0;
		for(int j=i->getStartBitNum();j<(i->getStartBitNum() + i->getBitsCount());j++)
		{		
			key_val<<=1;
			key_val |= (int)bit_word[j];
		}
		ret_str += (i->getStrVal(key_val)+"; ");
	}
	return ret_str;
}