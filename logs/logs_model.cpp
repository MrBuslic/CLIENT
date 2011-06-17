#include "logs_model.h"

int Logs_Model::rowCount(const QModelIndex &parent) const
{
	return logs.count();
}

QVariant Logs_Model::data(const QModelIndex &index, int role) const
{
	if(role != Qt::DisplayRole)
		return QVariant();
	else
		return logs.at(index.row());
}


void Logs_Model::addData(const QVariant &value)
{
	full_logs.append(value.toString());
	if(filter(value.toString()))
		logs.append(value.toString());
	emit dataChanged(QModelIndex(),QModelIndex());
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

//Функция фильтрации строк (лайт версия ^___^ )
bool Logs_Model::filter(QString str) const
{	
	if(filters.count()==0)
		return true;
	bool compare_result = false;

	for(int i=0; i<filters.count();i++)
		compare_result |= static_cast<bool>(str.contains(filters.at(i), Qt::CaseInsensitive));
	return compare_result;
}

//Функция добавления фильтра
void Logs_Model::add_filter(QString text)
{	
	filters.append(text);
	makeLogsForView();
	emit dataChanged(QModelIndex(),QModelIndex());
}

//Функция удаления фильтра
void Logs_Model::remove_filter(QString text)
{	
	if(!filters.removeOne(text))
		return;
	makeLogsForView();
	emit dataChanged(QModelIndex(),QModelIndex());
}

//Функция очистки списка фильтров
void Logs_Model::disable_filters()
{
	tmp_filters = filters; 
	filters.clear();
	logs = full_logs;
	emit dataChanged(QModelIndex(),QModelIndex());
}

//Функция возврата списка фильтров
void Logs_Model::backup_filters()
{
	filters = tmp_filters; 
	tmp_filters.clear();
	makeLogsForView();
	emit dataChanged(QModelIndex(),QModelIndex());
}

//Функция возвращает настройки
const QSettings* Logs_Model::getSettings() const
{
	return filters_settings;
}

//Функция формирования списка, выводимого на экран
void Logs_Model::makeLogsForView()
{
	logs.clear();
	for(int i =0;i<full_logs.count();i++)
	{
		if(filter(full_logs.at(i)))
			logs.append(full_logs.at(i));
	}	
}

//Функция очистки сообщений
void Logs_Model::clearLogs()
{
	logs.clear();
	emit dataChanged(QModelIndex(),QModelIndex());
}