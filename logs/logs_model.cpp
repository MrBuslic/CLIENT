#include "logs_model.h"

Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),addedLogsCount(0),
										addedProtocolsCount(0),limitVirtualRows(1000),
										paused(false),protocol_global_row_count(0),
										filters_settings(QCoreApplication::applicationDirPath()+"/filter_settings.ini",QSettings::IniFormat),
										log_global_row_count(0),
										db_addr(instruments::getMyCurrentIP()+ ":27017")

{
	DeviceMsgReader device_msg_reader;
	
	db  = new DBMClass(static_cast<QObject*>(this));

	if(device_msg_reader.read(QCoreApplication::applicationDirPath()+"/devices_msg.xml"))
		msg_decoding_mask = device_msg_reader.getDevicesMsg();

	QString cur_dt_str = QDateTime::currentDateTime().toString("yyyy.MM.dd_HH.mm.ss.txt");

	QDir appDir(QCoreApplication::applicationDirPath());
	QString logDirName = "Журнал и Протокол";
	if(!appDir.exists(logDirName))
		appDir.mkdir(logDirName);
	log_file = new QFile(QString("%1/%2/Журнал %3").arg(appDir.path()).arg(logDirName).arg(cur_dt_str));
	log_file->open(QIODevice::Append | QIODevice::Text);
	protocol_file = new QFile(QString("%1/%2/Протокол %3").arg(appDir.path()).arg(logDirName).arg(cur_dt_str));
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
						tmp_str += " 0x" + QString::number(word,16).toUpper();
					else
						tmp_str += QString("\n0x%1 - %2;").arg(QString::number(word,16).toUpper()).arg(decode_str);
				}
			}
		}
		else
			tmp_str += itr->toString();
		log_file->write("\n" + tmp_str.toUtf8());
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