#include "logs_model.h"

Logs_Model::Logs_Model(QObject* parent) : QAbstractListModel(parent),addedLogsCount(0),
										addedProtocolsCount(0),limitVirtualRows(2000),paused(false)
{
	db = new DBMClass;
	mutex = new QMutex();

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
	if(protocolType)
		return protocols.count();
	else
		return logs.count();
}

QVariant Logs_Model::data(const QModelIndex &index, int role) const
{
	QString row_index = QString::number(index.row())+":  ";
	if(role != Qt::DisplayRole)
		return QVariant();
	else
	{
		if(protocolType)
			return row_index+protocols.at(index.row());
		else
			return row_index+logs.at(index.row());
	}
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
	emit layoutAboutToBeChanged();
	addedLogsCount++;
	log_file->write("\n"+value.toUtf8());
	if(addedLogsCount==limitVirtualRows)
		saveLogsToFile();
	logs.append(value);
	if(logs.count()>limitVirtualRows)
		logs.removeAt(0);
	emit layoutChanged();
		//insertRow(logs.count());
}
void Logs_Model::addProtocol(const QString& value)
{
	emit layoutAboutToBeChanged();
	addedProtocolsCount++;
	protocol_file->write("\n"+value.toUtf8());
	if(addedProtocolsCount==limitVirtualRows)
		saveProtocolsToFile();
	protocols.append(value);
	if(protocols.count()>limitVirtualRows)
		protocols.removeAt(0);
	emit layoutChanged();
	//if(!paused&&protocolType)
		//insertRow(protocols.count());
		//this->reset();
	//emit protocolsLineAdded(value);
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
	reset();
}

void Logs_Model::setProtocolType(bool enable)
{
	protocolType = enable;
	emit typeChange();
	reset();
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

