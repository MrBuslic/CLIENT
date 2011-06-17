#ifndef LOGS_MODEL_H
#define LOGS_MODEL_H

#include <QSettings>
#include <QAbstractListModel>
#include <QStringList>
#include <QFile>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

class Logs_Model;
///Опредение глобального объекта содержащего модель данных (список) сообщений
typedef Loki::SingletonHolder<Logs_Model> LOGSMODEL;

/**
 *	\brief Описание модели данных сообщений
 */
class Logs_Model : public QAbstractListModel, boost::noncopyable
{
	Q_OBJECT

private:
	friend struct Loki::CreateUsingNew<Logs_Model>;

	Logs_Model(QObject* parent = NULL) : QAbstractListModel(parent)
	{
		QString fileName = "../filter_settings.ini";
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
	 *	\brief Функция добавления данных(сообщений)в модель
	 *	\param value - ссылка на данные
	 */
	void addData(const QVariant& value);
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
	*	\brief Функция отключения режима фильтрации
	*/
	void disable_filters();
	/**
	*	\brief Функция возврата к предыдущему списку фильтров
	*/
	void backup_filters();
	/**
	*	\brief Функция возвращает текущие настройки нтерфейса фильтров
	*/
	const QSettings* getSettings() const;
	/**
	*	\brief Функция очищает список выводимых сообщений
	*/
	void clearLogs();
private:
	/**
	*	\brief Функция формирования списка, выводимого на экран
	*/
	void makeLogsForView();
	///Список выводимых сообщений
	QStringList logs;
	///Список всех поступивших сообщений
	QStringList full_logs;
	//Список фильтров
	QStringList filters;
	///Временный список фильтров
	QStringList tmp_filters;
	///Натсройки нтерфейса фильтров
	QSettings* filters_settings;
};



#endif