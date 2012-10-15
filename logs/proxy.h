#pragma once

#include <QStringList>
#include <QSortFilterProxyModel>
#include <QtCore>

#include <memory>

class FilterText;
/**
 *!\class MSortFilterProxyModel
 * \brief Модель сортировки и фильтрации элементов списка сообщений
 */
class MSortFilterProxyModel : public QSortFilterProxyModel
{
	Q_OBJECT

public:
	/**
	 * \brief Конструктор класса MSortFilterProxyModel
	 *	\param parent - родительский графический объект
	 */
	MSortFilterProxyModel(QObject* parent = NULL);
	~MSortFilterProxyModel();
public slots:
	/**
	 * \brief Добавление нового фильтра
	 *	Пустой фильтр не добавляется
	 *	\param fl - фильтр
	 *	\param state - состояние фильтра(включающий/исключающий)
	 *	\return Успешность операции добавления фильтра
	 */
	bool addFilter(const QString& fl, bool state);
	/**
	 *	\brief Удаление фильтра
	 *	Пустой фильтр не удаляется
	 *	\param fl - фильтр
	 *	\param state - состояние фильтра(включающий/исключающий)
	 *	\return Успешность операции удаления фильтра
	 */
	bool removeFilter(const QString& fl, bool state);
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
	///Фильтр сообщений
	std::auto_ptr<FilterText> ft;
	///Список включающих фильтров
	QStringList inc_filters;
	///Список исключающих фильтров
	QStringList exc_filters;
};

/**
 *!\class ProtSortFilterProxyModel
 * \brief Модель сортировки и фильтрации элементов списка протоколов ИОК
 */
class ProtSortFilterProxyModel : public QSortFilterProxyModel
{
public:
	/**
	 * \brief Конструктор класса ProtSortFilterProxyModel
	 *	\param parent - родительский графический объект
	 */
	ProtSortFilterProxyModel(QObject* parent = NULL) : QSortFilterProxyModel(parent){}
	/**
	 * \brief Установка диапазона фильтрации по дате и времени
	 *	\param startDateTime - дата и время начала
	 *	\param endDateTime - дата и время завершения
	 */
	void setDT(QDateTime startDateTime, QDateTime endDateTime);
private: 
	///Дата и время начала
	QDateTime startDT;
	///Дата и время завершения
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