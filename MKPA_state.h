#pragma once

#include <QAbstractTableModel>
#include <QVector>
#include <QStringList>

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

#include <loki/Typelist.h>
#include <loki/HierarchyGenerators.h>

class MKPA_state;

///Структура неименованных значений типа "запись". Используется для хранения идентификаторов модуля, устройства и результата тестирования
typedef Loki::Tuple<Loki::TL::MakeTypelist<QString, QString, QString>::Result> DEVICE_INFO;

///Опредение глобального объекта содержащего текущее состояние модулей МКПА
typedef Loki::SingletonHolder<MKPA_state> MKPASTATE;

/**
 *	\brief Описание состояния устройств МКПА и БКУПИ в виде модели MVC архитектуры
 */
class MKPA_state : public QAbstractTableModel, public boost::noncopyable
{
	Q_OBJECT
private:
	friend struct Loki::CreateUsingNew<MKPA_state>;

	MKPA_state(QObject* parent = NULL) : QAbstractTableModel(parent){};
	~MKPA_state(){};
public:
	///Тип хранилища результатов тестирования модулей и входящих в них устройств
	typedef QVector<DEVICE_INFO> DEV_MAP;

	/**
	 *	\brief Запись данных о результатах тестирования модуля
	 *
	 *	После получения сообщения от сервера, модель заполняется результатами тестирования. 
	 *	\param module - идентификатор модуля
	 *	\param device - идентификатор устройства
	 *	\param state - текстовое сообщение о результате тестирования
	 */
	void SetModuleState(const QString& module, const QString& device, const QString& state)
	{
		modules.push_back(DEVICE_INFO());
		Loki::Field<0>(modules.back()) = module;
		Loki::Field<1>(modules.back()) = device;
		Loki::Field<2>(modules.back()) = state;
	}

	/**
	 *	\brief Возвращает количество результатов тестирования записанных в модель
	 *
	 *	Управляет количеством строк в средствах отображения модели, например в QListView
	 *	\param parent - ссылка на первый индекс в средстве отображения модели
	 *	\return количество строк содержащихся в модели
	 */
	int rowCount(const QModelIndex& parent) const;
	/**
	 *	\brief Возвращает количество полей в результатах тестирования
	 *	\param parent - ссылка на первый индекс в средстве отображения модели
	 *	\return Количество столбцов - полей в ответе от сервера о результатах тестирования
	 */
	int columnCount(const QModelIndex& parent) const;
	/**
	 *	\brief Вывод результатов тестирования устройств МКПА
	 *
	 *	Средство отображения результата опрашивает модель через эту функцию о данных полученных от сервера
	 *	\param index - строка и столбец запрашиваемых данных
	 *	\param orient - направление вывода текста (вертикальное, горизонтальное)
	 *	\param role - цель опроса (форматирование вывода, вывод непосредственно данных и т.д.)
	 *	\return Запрашиваемые данные. В случае если данных с такими координатами нет, или запрашиваемая цель опроса неподдерживается, возвращается QVariant()
	 */
	QVariant data(const QModelIndex& index, int role) const;
	/**
	 *	\brief Вывод заголовков данных для средств отображения модели
	 *	\param section - индекс столбца
	 *	\param orient - направление вывода текста (вертикальное, горизонтальное)
	 *	\param role - цель опроса (форматирование вывода, вывод непосредственно данных и т.д.)
	 *	\return Запрашиваемые заголовки. В случае если заголовка для требуемого столбца нет, или запрашиваемая цель опроса неподдерживается, возвращается QVariant()
	 */
	QVariant headerData(int section, Qt::Orientation orient, int role = Qt::DisplayRole) const;

private:
	///Данные модели, содержащие результаты тестирования устройств
	DEV_MAP modules;
};
