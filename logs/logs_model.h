#ifndef LOGS_MODEL_H
#define LOGS_MODEL_H

#include <QSettings>
#include <QAbstractListModel>
#include <QStringList>
#include <QFile>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

#include "proxy.h"

class Logs_Model;
///Опредение глобального объекта содержащего модель данных (список) сообщений
typedef Loki::SingletonHolder<Logs_Model> LOGSMODEL;

/**
 *	\brief Описание модели данных сообщений
 */
class Logs_Model : public QAbstractListModel/*, boost::noncopyable*/
{
	Q_OBJECT

/*private:*/
public:
	friend struct Loki::CreateUsingNew<Logs_Model>;

	Logs_Model(QObject* parent = NULL) : QAbstractListModel(parent)
	{
		QString fileName = "../filter_settings.ini";
		protocolType = true;
		start_protocol_index = 0;
		start_log_index = 0;
		if(!QFile::exists(fileName))
		{
			filters_settings = new QSettings(fileName,QSettings::IniFormat,this);
			filters_settings->setIniCodec("cp1251");
			makeDefaultFilterSettings(filters_settings);
		}
		else
		{
			filters_settings = new QSettings(fileName,QSettings::IniFormat,this);
			filters_settings->setIniCodec("cp1251");
		}
	};
	~Logs_Model(){};

public:
	void setFilterProxy(MSortFilterProxyModel* proxyModel);
	 /**
	 *	\brief Функция возвращает количество строк в модели , прошедших фильтрацию
	 *  Требуется для формирования строк в средстве отображения модели
	 *	\param parent - ссылка на первый индекс в средстве отображения модели
	 *	\return Количество строк в модели 
	 */
	int rowCount(const QModelIndex& parent) const;
	 /**
	 *	\brief Функция возвращает данные из модели по индексу
	 *	\param index - ссылка на индекс в модели средства отображения
	 *	\param role - цель опроса (форматирование вывода, вывод непосредственно данных и т.д.)
	 *	\return Данные из модели по индексу
	 */
	QVariant data(const QModelIndex& index, int role) const;
	 /**
	 *	\brief Функция добавления данных(сообщений)в модель в журнал
	 *	\param value - ссылка на данные
	 */
	void addLog(const QVariant& value);
		/**
	 *	\brief Функция добавления данных(сообщений)в модель в протокол
	 *	\param value - ссылка на данные
	 */
	void addProtocol(const QVariant& value);
	 /**
	 *	\brief Функция инициализации настроек режима фильтрации по умолчанию
	 *	\param settings - указатель на настройки
	 */
	void makeDefaultFilterSettings(QSettings* settings);
	 /**
	 *	\brief Функция фильтрации данных(строк) возвращаемых моделью
	 *	\param str - строка
	 *	\return Результат успешности прохождения фильтрации(если "false" строка не выводится)
	 */
	bool filter(QString str) const;
	 /**
	 *	\brief Функция добавления фильтра
	 *	\param text - строковый фильтр
	 */
	void add_filter(QString text);
	/**
	*	\brief Функция удаления фильтра
	*	\param text - строковый фильтр
	*/
	void remove_filter(QString text);
	/**
	*	\brief Функция включения режима фильтрации
	*/
	void enable_filters(bool enable);
	/**
	*	\brief Функция возвращает текущие настройки нтерфейса фильтров
	*/
	const QSettings* getSettings() const;
	/**
	*	\brief Функция очищает список выводимых сообщений
	*/
	void clearLogs();
	/**
	*	\brief Функция смены типа выводимых сообщений
	*/
	void changeType();
private:
	/**
	*	\brief Функция формирования списка, выводимого на экран
	*/
	void makeLogsForView();
	///Список выводимых сообщений (Журнал)
	QStringList logs;
	///Список выводимых сообщений (Протокол)
	QStringList protocols;
	///Натсройки нтерфейса фильтров
	QSettings* filters_settings;
	///Тип выводимых сообщений (true - Протокол, false - Журнал)
	bool protocolType;
	int start_protocol_index;
	int start_log_index;
	MSortFilterProxyModel* proxy; 
};



#endif