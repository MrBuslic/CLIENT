#pragma once

//#include <QAbstractTableModel>
#include <QStandardItemModel>
#include <QVector>
#include <QStringList>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

#include <loki/Typelist.h>
#include <loki/HierarchyGenerators.h>

class MKPA_state;

///Опредение глобального объекта содержащего текущее состояние модулей МКПА
typedef Loki::SingletonHolder<MKPA_state> MKPASTATE;
/**
 *	\brief Описание состояния устройств МКПА и БКУПИ в виде модели MVC архитектуры
 */
class MKPA_state : public QStandardItemModel, public boost::noncopyable
{
	Q_OBJECT
private:
	friend struct Loki::CreateUsingNew<MKPA_state>;
	/**
	*	\brief Конструктор класса MKPA_state
	*	\param parent - родительский графический объект
	*/
	MKPA_state(QObject* parent = NULL) : QStandardItemModel(parent){tested = false;}
	~MKPA_state(){};
public:
	/**
	 *	\brief Вовращает флаг окончания тестирования
	 *	\return Флаг окончания тестирования
	 */
	const bool& isTested()
	{
		return tested;
	}
	 /**
	 *	\brief Окончание тестирования устройств
	 *
	 */
	void testComplete()
	{
		tested = true;
	}
	 /**
	 *	\brief Задание начального состояния устройств
	 *
	 */
	void defaultData();
	/**
	*	\brief Запись данных о состоянии модуля
	*
	*	\param device - идентификатор устройства
	*	\param state - текстовое сообщение
	*	\param _reset - признак обновления модели
	*/
    void SetModuleState(const QString& device, const QString& state, bool _reset = true);
	/**
	*	\brief Очистка данных о состоянии модуля
	*
	*	\param device - идентификатор устройства
	*/
	void ClearModuleState(const QString& device);
	/**
	*	\brief Сброс модели
	*/
	void ResetModel()
	{
		reset();
	}
	/**
	*	\brief Выдает строку с состояниями устройств
	*	\return Cтроку с состояниями устройств
	*/
	QString getStates();
private:
	//Флаг окончания тестирования
	bool tested;
	/**
	*	\brief Добавляет устройство к дереву
	*   По списку имен определяет элемент в дереве и иерархически из списка добавляет элементы в дерево
	*	\param parent - элемент дерева устройств
	*	\param keys_list - иерархический список имен устройств
	*	\param status - состояние устройства
	*/
    void addDevice(QStandardItem* parent, QStringList keys_list, QString status);
	/**
	*	\brief Очищает статус устройства
	*   По списку имен определяет элемент в дереве и иерархически из списка добавляет элементы в дерево
	*	\param parent - элемент дерева устройств
	*	\param keys_list - иерархический список имен устройств
	*/
	void clearDevice(QStandardItem* parent, QStringList keys_list);
	/**
	*	\brief Ищет элемент в дереве устройств
	*	\param parent - корневой элемент поиска
	*	\param text - имя устройства
	*	\return Элемент дерева устройств
	*/
    QStandardItem* findChild(QStandardItem* parent, QString text);
	/**
	*	\brief Возвращает состояние устройства
	*	\param item - корневой элемент поиска
	*	\param text - имя устройства
	*/
	QString getModuleStatesStr(QStandardItem* item, QString text);
};
