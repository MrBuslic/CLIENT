#pragma once
#include <winsock2.h>
//#include <QAbstractTableModel>
#include <QStandardItemModel>
#include <QVector>
#include <QStringList>

#include <boost/noncopyable.hpp>

#include <loki/Typelist.h>
#include <loki/HierarchyGenerators.h>

class MKPA_state;

///Опредение глобального объекта содержащего текущее состояние модулей МКПА

/**
 *	\brief Описание состояния устройств МКПА и БКУПИ в виде модели MVC архитектуры
 */
class MKPA_state : public QObject, boost::noncopyable
{
Q_OBJECT
private:
	/**
	*	\brief Конструктор класса MKPA_state
	*	\param parent - родительский графический объект
	*/
	MKPA_state(QObject* parent = 0) : QObject(parent), tested(false)
	{}
	///Модель состояний устройств МКПА
	QStandardItemModel mkpa_devices_model;
	///Модель состояний устройств БКУПИ
	QStandardItemModel bkupi_devices_model;
public:
	/**
	*	\brief Возвращает модель состояний устройств МКПА
	*	\return parent - Модель состояний устройств МКПА
	*/
	QStandardItemModel* getMKPADevicesModel();
	/**
	*	\brief Возвращает модель состояний устройств БКУПИ
	*	\return parent - Модель состояний устройств БКУПИ
	*/
	QStandardItemModel* getBKUPIDevicesModel();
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
	void setTestState(bool test_state)
	{
		tested = test_state;
	}
	 /**
	 *	\brief Задание начального состояния устройств
	 *
	 */
	void defaultData();
	/**
	*	\brief Запись данных о состоянии устройства МКПА
	*
	*	\param device - идентификатор устройства
	*	\param state - текстовое сообщение
	*/
    bool SetMKPAModuleState(const QString& device, const QString& state);
	/**
	*	\brief Запись данных о состоянии устройства БКУПИ
	*
	*	\param device - идентификатор устройства
	*	\param state - текстовое сообщение
	*/
	void SetBKUPIModuleState(const QString& device, const QString& state, QString state_code = "");
	/**
	*	\brief Очистка данных о состоянии модуля
	*
	*	\param device - идентификатор устройства
	*/
	void ClearBKUPIDevicesModuleState(const QString& device);
	/**
	*	\brief Выдает строку с состояниями устройств
	*	\return Cтроку с состояниями устройств
	*/
	QString getStates();
	QString getIbepState();
	void setIbepState(const QString& str);
	static MKPA_state& Instance()
	{
		static MKPA_state inst;
		return inst;
	}
	MKPA_state(MKPA_state const&) = delete;
	MKPA_state& operator= (MKPA_state const&) = delete;
private:
	QString ibep_state;
	QMap<QString, QString> dev_state_map;
	//Флаг окончания тестирования
	bool tested;
	/**
	*	\brief Добавляет устройство к дереву
	*   По списку имен определяет элемент в дереве и иерархически из списка добавляет элементы в дерево
	*	\param parent - элемент дерева устройств
	*	\param keys_list - иерархический список имен устройств
	*	\param status - состояние устройства
	*/
    void addDevice(QStandardItem* parent, QStringList keys_list, QString status, QString state_code = "");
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
signals:
	/**
	*	\brief Сигнал необходимости раскрытия вложенных элементов
	*	\param index - индекс в модели состояний устройств БКУПИ
	*/
	void needExpand(const QModelIndex& index);
};
