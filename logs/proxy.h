#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>
#include <QtCore>

/**
 *!\class MSortFilterProxyModel
 * \brief Диалоговое окно с информацией о текущей смене режима
 */
class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	///Конструктор класса MSortFilterProxyModel
	MSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent) ,
													chf_settings(QCoreApplication::applicationDirPath()+"/chosen_filters.ini",QSettings::IniFormat)
	{
		chf_settings.setIniCodec("UTF-8");
	}
public slots:
	/**
	 * \brief Добавление нового фильтра
	 *	Пустой фильтр не добавляется
	 *	\param fl - фильтр
	 *	\param state - состояние фильтра(включающий/исключающий)
	 *	\return Успешность операции добавления фильтра
	 */
	bool addFilter(const QString& fl,bool state);
	/**
	 *	\brief Удаление фильтра
	 *	Пустой фильтр не удаляется
	 *	\param fl - фильтр
	 *	\return Успешность операции удаления фильтра
	 */
	bool removeFilter(const QString& fl);
	/**
	 * \brief Добавление нового фильтра в файл настроек
	 *	\param fl - фильтр
	 *	\param state - состояние фильтра(включающий/исключающий)
	 */
	void addFilterToSettings(const QString& fl,bool state);
	/**
	 *	\brief Удаление фильтра из файла настроек
	 *	\param fl - фильтр
	 */
	void removeFilterFromSettings(const QString& fl);
protected:
	/**
	 *	\brief Фильтрация данных
	 *	Пустой фильтр не удаляется
	 *	\param sourceRow - строка источник
	 *	\param sourceParent - индекс модели
	 *	\return Успешность резльтата фильтрации строки
	 */
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
private:
	///Файл настроек фильтров(содержит текущий список фильтров)
	QSettings chf_settings;
	//Список включающих фильтров
	QStringList inc_filters;
	//Список исключающих фильтров
	QStringList exc_filters;
};

class ProtSortFilterProxyModel : public QSortFilterProxyModel
{
public:
	ProtSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent){}
	void setDT(QDateTime startDateTime,QDateTime endDateTime);
private: 
	QDateTime startDT;
	QDateTime endDT;
protected:
		/**
	 *	\brief Фильтрация данных
	 *	\param sourceRow - строка источник
	 *	\param sourceParent - индекс модели
	 *	\return Успешность резльтата фильтрации строки
	 */
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
};