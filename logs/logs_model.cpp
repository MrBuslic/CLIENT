#include "logs_model.h"

void Logs_Model::setFilterProxy(MSortFilterProxyModel* proxyModel)
{
	proxy = proxyModel;
}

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
	logs.append(value.toString());
	this->reset();
}

//Ôóíêöèÿ ñîçäàíèÿ íàñòğîåê ôèëüòğà ïî óìîë÷àíèş
void Logs_Model::makeDefaultFilterSettings(QSettings* settings)
{
	settings->setValue("Ñ×ÁÈ/÷òåíèå_Ñ×ÁÈ", "÷òåíèå_Ñ×ÁÈ");
	settings->setValue("Ñ×ÁÈ/êîíòğîëü_Ñ×ÁÈ", "êîíòğîëü_Ñ×ÁÈ");
	settings->setValue("Ñ×ÁÈ/êîíòğîëü_Ñ×ÁÈ/êîíòğîëü ØÄ", "êîíòğîëü ØÄ");
	settings->setValue("Ñ×ÁÈ/êîíòğîëü_Ñ×ÁÈ/êîíòğîëü ØÀ", "êîíòğîëü ØÀ");
	settings->setValue("Ñ×ÁÊ/÷òåíèå_Ñ×ÁÊ", "÷òåíèå Ñ×ÁÊ");
	settings->setValue("Ñ×ÁÊ/êîíòğîëü_Ñ×ÁÊ", "êîíòğîëü Ñ×ÁÊ");

	settings->sync();
}

//Ôóíêöèÿ äîáàâëåíèÿ ôèëüòğà
void Logs_Model::add_filter(QString text)
{	
	proxy->AddFilter(text);
	reset();
}

//Ôóíêöèÿ óäàëåíèÿ ôèëüòğà
void Logs_Model::remove_filter(QString text)
{	
	proxy->RemoveFilter(text);
	reset();
}

//Ôóíêöèÿ î÷èñòêè ñïèñêà ôèëüòğîâ
void Logs_Model::enable_filters(bool enable)
{
	proxy->EnableFilter(enable);
	reset();
}

//Ôóíêöèÿ âîçâğàùàåò íàñòğîéêè
const QSettings* Logs_Model::getSettings() const
{
	return filters_settings;
}

//Ôóíêöèÿ î÷èñòêè ñîîáùåíèé
void Logs_Model::clearLogs()
{
	proxy->Permit(true);
	reset();
}