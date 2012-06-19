#include "logs_model.h"
#include "../MKPA_state.h"

Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),
										addedLogsCount(0),
										addedProtocolsCount(0),
										paused(false),protocol_global_row_count(0),
										filters_settings(QCoreApplication::applicationDirPath()+"/filter_settings.ini",QSettings::IniFormat),
										log_global_row_count(0), 
										protocolType(PROTOCOLS),
										start_date_time(QDateTime::currentDateTime()),
										consoleMode(false),
										ch_filter_name("chosen_filters"),
										db_is_connected(false)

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
	try
	{
		if(role != Qt::DisplayRole)
			return QVariant();

		if(paused)
			return (protocolType == PROTOCOLS) ? pause_protocols.at(index.row()) : pause_logs.at(index.row());
		else
			return (protocolType == PROTOCOLS) ? protocols.at(index.row()) : logs.at(index.row());
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION data", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));

		return QVariant();
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! data", "КРАБ СДОХ Х__Х\\/\nRIP");
		return QVariant();
	}
}

void Logs_Model::saveLogsToFile()
{
	log_file->close();
	log_file->open(QIODevice::Append | QIODevice::Text);
}
void Logs_Model::saveProtocolsToFile()
{
	protocol_file->close();
	protocol_file->open(QIODevice::Append | QIODevice::Text);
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
	try
	{
		log_global_row_count++;
		addedLogsCount++;
		QString tmp_str(QString::number(log_global_row_count)+":  ");

		if(!paused && protocolType == LOGS)
			emit layoutAboutToBeChanged();

		logs.append(tmp_str+value);
		if(logs.count()>limitVirtualRows)
			logs.removeFirst();
	
		if(!paused && protocolType == LOGS)
			emit layoutChanged();
	
		log_file->write(QString(tmp_str+value+"\n").toUtf8());
		if(addedLogsCount==limitVirtualRows)
		{
			addedLogsCount =0;
			saveLogsToFile();
		}
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION addLog", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! addLog", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}

void Logs_Model::addLogList(QVariantList message_list)
{
	try
	{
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

					for(int i = 0; i < tmp_words_list.count(); ++i)
					{
						int word = tmp_words_list[i].toInt();
						QString decode_str = decodeSrvWord(addr, sub_addr, i, word, ok_word_wrap);
						tmp_str += (decode_str.isEmpty()) ? QString(" 0x") + QString("%1").arg(word,4,16,QChar('0')).toUpper()
									: QString("0x") + QString("%1").arg(word,4,16,QChar('0')).toUpper()+QString(" -%1%2").arg(ok_word_wrap ? "\n\t" : " ").arg(decode_str);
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
		
			if(!paused && protocolType == LOGS)
				emit layoutAboutToBeChanged();

			logs.append(tmp_str);
			if(logs.count() > limitVirtualRows)
				logs.removeFirst();
		
			if(!paused && protocolType == LOGS)
				emit layoutChanged();
		}
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION addLogList", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! addLogList", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}

void Logs_Model::addProtocol(const QString& value)
{
	try
	{
		protocol_global_row_count++;
		QString tmp_str(QString::number(protocol_global_row_count)+":  ");
		addedProtocolsCount++;
		QString line = QString("%1%2\n").arg(tmp_str).arg(value);
		if(consoleMode)
			LOGSMODEL::Instance().strToTestFile(line);

		if(!paused && protocolType == PROTOCOLS)
			emit layoutAboutToBeChanged();

		protocols.append(tmp_str+value);

		if(protocols.count() > limitVirtualRows)
			protocols.removeFirst();
	
		if(!paused && protocolType == PROTOCOLS)
			emit layoutChanged();

		protocol_file->write(line.toUtf8());
		if(addedProtocolsCount==limitVirtualRows)
		{
			addedProtocolsCount = 0;
			saveProtocolsToFile();
		}

		emit protocolsLineAdded(value);
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION addProtocol", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! addProtocol", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}
//Функция создания настроек фильтра по умолчанию
void Logs_Model::makeDefaultFilterSettings(QSettings& settings)
{
	QVariantList status_list;
	status_list.push_back(true);
	settings.setValue("СЧБИ", status_list);
	settings.sync();
}

QStringList Logs_Model::getFiltersNames() const
{
	QStringList ret_list = filters_settings.allKeys();
	ret_list.removeOne(ch_filter_name);
	return ret_list;
}

QStringList Logs_Model::getChosenFiltersNames() const
{
	return filters_settings.value(ch_filter_name).toStringList();
}

QVariantList Logs_Model::getFilterValue(QString name) const
{
	return (ch_filter_name != name) ? filters_settings.value(name).toList() : QVariantList();
}

void Logs_Model::addChosenFilter(QString name)
{
	QStringList vals = filters_settings.value(ch_filter_name).toStringList();
	if(name.isEmpty() || (ch_filter_name == name) || vals.contains(name))
		return;
	filters_settings.setValue(ch_filter_name, vals << name);
	filters_settings.sync();
	emit filterChosenChanged(name, Qt::Checked);
}

void Logs_Model::removeChosenFilter(QString name)
{
	QStringList vals = filters_settings.value(ch_filter_name).toStringList();
	vals.removeOne(name);
	filters_settings.setValue(ch_filter_name, vals);
	filters_settings.sync();
	emit filterChosenChanged(name, Qt::Unchecked);
}

void Logs_Model::setFilterValueToSettings(QString cut_name, QString full_name, QVariant value)
{
	if(ch_filter_name == full_name)
		return;
	filters_settings.setValue(full_name,value);
	filters_settings.sync();
	emit filterStateChanged(cut_name,value.toList().last().toBool());
}

void Logs_Model::removeFilterFromSettings(QString cut_name, QString key)
{
	if(ch_filter_name == key)
		return;
	QStringList tmp_list = getChosenFiltersNames();
	if(tmp_list.contains(key))
		removeChosenFilter(key);
	filters_settings.remove(key);
	filters_settings.sync();
}

//Функция очистки сообщений
void Logs_Model::clearLogs()
{
	try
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
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION clearLogs", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! clearLogs", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}

void Logs_Model::setProtocolType(int prot_type)
{
	try
	{
		emit layoutAboutToBeChanged();
		protocolType = (prot_type == PROTOCOLS) ? PROTOCOLS : LOGS;
		emit layoutChanged();
		emit typeChanged(prot_type);
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION setProtocolType", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! setProtocolType", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}
int Logs_Model::getProtocolType()
{
	return protocolType;
}
void Logs_Model::setPause(bool _paused)
{
	try
	{
		paused = _paused;
		pause_logs.clear();
		pause_protocols.clear();
		pause_logs = logs;
		pause_protocols = protocols;

		if(!paused)
			reset();
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION setPause", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! setPause", "КРАБ СДОХ Х__Х\\/\nRIP");
	}
}

QString Logs_Model::decodeSrvWord(int addr, int sub_addr, int word_num, int word, bool word_wrap)
{
	try
	{
		if(msg_decoding_mask.isEmpty())
			return "";

		QString ret_str="";
		QVector<BitStrVal> bit_str_vals_map = msg_decoding_mask[addr][sub_addr][word_num];

		for(QVector<BitStrVal>::iterator i = bit_str_vals_map.begin(); i != bit_str_vals_map.end(); ++i)
		{
			unsigned short key_val = word;
			unsigned short max_val = (i->getStartBitNum() + i->getBitsCount());
			if(max_val > 16)
				return (ret_str += QString("Ошибка выход за пределы слова (номер бита %1 количество бит под значение %2)").arg(i->getStartBitNum()).arg(i->getBitsCount()));

			key_val = key_val <<  (16 - max_val);
			key_val = key_val >> (16 - max_val + i->getStartBitNum());

			QString str_val = i->getStrVal(key_val);
			if(!str_val.isEmpty())
				ret_str += QString("%1;%2").arg(str_val).arg(word_wrap ? "\n\t" : " ");
			else
				ret_str += QString("%1 = %2;%3").arg(i->getName()).arg(key_val).arg(word_wrap ? "\n\t" : " ");
		}
		ret_str.chop(1);

		return ret_str;
	}
	catch(std::exception exp)
	{
		QMessageBox::critical(0, "STD EXCEPTION setPause", QString("КРАБ СДОХ Х__Х\\/\nRIP\n%1").arg(exp.what()));
		return "";
	}
	catch(...)
	{
		QMessageBox::critical(0, "НЕИЗВЕСТНАЯ ОШИБКА! setPause", "КРАБ СДОХ Х__Х\\/\nRIP");
		return "";
	}
}


/*void Logs_Model::makeNewDBRecord(QString fname, QString in_path, QDateTime dt)
{	
	
	if(db->hasCollection(col_name))
	{
		db->insertData(col_name, QString("{datetime:\"%1\",fileName:\"%2\",host:\"%3\",protInternalPath:\"%4\"}")
								.arg(dt.toString("yyyy.MM.dd_HH.mm.ss"))
								.arg(fname)
								.arg(getDBAddress())
								.arg(in_path)
					  );
	}
}*/

void Logs_Model::statusChangeToFile(const QString& time)
{
	QTextStream out(status_file);
	out << QString("Дата: %1; Время: %2\n %3\n").arg(QDate::currentDate().toString("dd.MM.yyyy")).arg(time).arg(MKPASTATE::Instance().getStates());
}

void Logs_Model::Init(QStringList db_servers)
{	
	db_is_connected = db->connectToDB(col_name, op->get(ClientOptions::DB_NAME).toString(), db_servers);
	if(db_is_connected)//todo Параметры в настроечный файл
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

