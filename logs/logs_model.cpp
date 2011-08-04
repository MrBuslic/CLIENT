#include "logs_model.h"

void Logs_Model::setFilterProxy(MSortFilterProxyModel* proxyModel)
{
	proxy = proxyModel;
}

int Logs_Model::rowCount(const QModelIndex &parent) const
{
	if(protocolType)
		return protocols.count()- start_protocol_index;
	else
		return logs.count()- start_log_index;
}

QVariant Logs_Model::data(const QModelIndex &index, int role) const
{
	if(role != Qt::DisplayRole)
		return QVariant();
	else
	{
		if(protocolType)
			return protocols.at(start_protocol_index+index.row());
		else
			return logs.at(start_log_index+index.row());
	}
}


void Logs_Model::addLog(const QVariant &value)
{
	logs.append(value.toString());
	this->reset();
}
void Logs_Model::addProtocol(const QVariant& value)
{
	protocols.append(value.toString());
	this->reset();
}
//Функция создания настроек фильтра по умолчанию
void Logs_Model::makeDefaultFilterSettings(QSettings* settings)
{
	settings->setValue("СЧБИ/чтение_СЧБИ", "чтение_СЧБИ");
	settings->setValue("СЧБИ/контроль_СЧБИ", "контроль_СЧБИ");
	settings->setValue("СЧБИ/контроль_СЧБИ/контроль ШД", "контроль ШД");
	settings->setValue("СЧБИ/контроль_СЧБИ/контроль ША", "контроль ША");
	settings->setValue("СЧБК/чтение_СЧБК", "чтение СЧБК");
	settings->setValue("СЧБК/контроль_СЧБК", "контроль СЧБК");
	settings->sync();
}

//Функция добавления фильтра
void Logs_Model::add_filter(QString text)
{	
	proxy->AddFilter(text);
	reset();
}

//Функция удаления фильтра
void Logs_Model::remove_filter(QString text)
{	
	proxy->RemoveFilter(text);
	reset();
}

//Функция очистки списка фильтров
void Logs_Model::enable_filters(bool enable)
{
	proxy->EnableFilter(enable);
	reset();
}

//Функция возвращает настройки
const QSettings* Logs_Model::getFilterSettings() const
{
	return filters_settings;
}
//Функция возвращает настройки
void Logs_Model::setFilterSettings(const QStringList& _filters)
{
	filters_settings->clear();
	for(int i=0;i<_filters.count();i++)
		filters_settings->setValue(_filters.at(i),_filters.at(i).split("/").last());
	filters_settings->sync();
}

//Функция очистки сообщений
void Logs_Model::clearLogs()
{
	if(protocolType)
		start_protocol_index = protocols.count();
	else
		start_log_index = logs.count();
	reset();
}

void Logs_Model::changeType()
{
	protocolType = !protocolType;
	reset();
}