#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>
#include <QStandardItem>
#include <QTreeWidgetItem>
#include <QGraphicsDropShadowEffect>

namespace instruments{
	QString QVariantToString(const QVariant& val, bool hexformat);
	/**
	*	\brief Перевод массива в строку
	*	\param list - массив данных
	*	\return Строка с данными массива
	*/
	QString variantListToString(const QVariantList& list, bool hexformat =false);
	/**
	*	\brief Перевод таблицы соответствия в список
	*	\param m_map - таблица соответствия
	*	\return Список данных таблицы
	*/
	QVariantList MapToList(const QVariantMap& m_map);
	/**
	*	\brief Проверка интерпретируемой программы на языке JS на ошибки
	*	\param fileName - имя файла
	*	\param errors - список ошибок
	*	\return Результат проверки
	*/
	QStringList checkFile(const QString& fileName);
	/**
	*	\brief Создание описания функций
	*/
	void make_JSDescription();
	/**
	*	\brief Возврат главного шаблона шрифта
	*	\return Шаблон шрифта
	*/
	QFont mainFont();
	/**
	*	\brief Возврат главного шаблона шрифта
	*	\return Шаблон шрифта
	*/
	QFont journalFont();
	/**
	*	\brief Поиск элемента по имени в дереве
	*	\param item - корневой элемент поиска
	*	\param processName - имя элемента
	*	\return Указатель на элемент
	*/
	QStandardItem* findTreeItem(QStandardItem* item,const QString& processName, int role = Qt::DisplayRole);
	/**
	*	\brief Создание сообщения протокола об успешности выполнения директивы и добавление его в протокол
	*	\param log_str - строка с именем директивы и её значения параметров
	*	\param res - результат выполнения
	*/
	void makeProtocolMessage(QString log_str, QVariant res);
	/**
	*	\brief Подключение обработки сигналов сервера
	*	Обрабатываются следующие сигналы:
	*	- добавление строки в протокол
	*	- добавление строки в журнал
	*	- изменение состояния устройства
	*	- вызов диалога оператору с выбором пути продолжения выполения
	*	- тестирование устройства пройдено успешно
	*	- тестирование устройства не пройдено
	*	
	*	\param signal_obj - источник сигналов(Сервер)
	*	\param slot_obj - обработчик сигналов
	*/
	void makeConnectsToServer(QObject* signal_obj,QObject* slot_obj);
	/**
	*	\brief Вывод сообщени оператору о смене режима работы
	*	\param text - режим в который осуществляется переход 
	*/
	void changeModeMsg(const QString& text);
	/**
	*	\brief Чтение файла
	*	\param fileName - имя файла
	*	\return Содержимое файла
	*/
	QString readFile(const QString& fileName);
	/**
	*	\brief Выполнение директивы в ГПИД
	*	\param name - имя
	*	\param head - заголовок
	*	\param values - значения параметров
	*	\param show_values - отображаемые значения параметров
 	*	\param logging - флаг протоколирования
	*	\return Результат выполнения директивы
	*/
	QVariant exe_com(const QString& name, const QString& head, QVariantList& values=QVariantList(),const QStringList& show_values=QStringList(), bool logging = false, bool unblock_gui = false);
	/**
	*	\brief Проверка параметров директивы
	*	\param params - список параметров
	*	\return Результат проверки
	*/
	bool checkCommandParams(const QVariantList& params);
	/**
	*	\brief Вывод диалога о наличие незаполненного параметра с подтверждением продолжения
	*	\param params - список параметров
	*	\return Результат выбора
	*/
	bool makeParamInputCriticalMsg(const QVariantList& params);
	/**
	*	\brief Смена раскладки клавиатуры
	*	\param lng - язык раскладки ("RUS" - русский, остальное - английский)
	*/
	//void setKeyBoardLanguage(QString lng);
	/**
	*	\brief Задание картинки элемента дерева фильтров
	*	Выставляется картинка отвечающая новому состоянию
	*	Меняется старое состояние элемента на новое
	*	\param item - элемент дерева фильтров
	*	\param state - состояние фильтра
	*/
	void setFilterItemIcon(QTreeWidgetItem* item,bool state);
	/**
	*	\brief Вывод упращенного диалога с алтернативами "Да","Нет"
	*	\param title - титульная строка
	*	\param text - текст сообщения
	*	\return Результат выбора
	*/
	bool showSimpleMsg(QString title,QString text);
		/**
	*	\brief Вывод диалога с алтернативами "Да","Нет",с возможностью отключения повторного вывода
	*	и с информированием о проведении тестирования устройств
	*	При включении флага отмены повторного уведомления сообщени больше не выводиться
	*	Если тестирование небыло проведено то выводиться сообщение об отказе продолжения
	*	\param tested - флаг проведения тестирования
	*	\param noNotification - флаг отказа от повторного уведомления
	*	\param text - текст сообщения
	*	\return Результат выбора
	*/
	bool showAdvanceMsg(bool tested, bool& confirm_msg, QString text, bool checkBox = true);
	/**
	*	\brief Перевод данных из QVariant в формат скрипта
	*	\param val - данные
	*	\param eng - МИИП
	*	\return Данные в формате скрипта
	*/
	QScriptValue QVariantToScriptValue(QVariant val,QScriptEngine* eng);
	/**
	*	\brief Перевод значения в формате скрипта в строку
	*	\param val - данные
	*	\return Переведенное в строку значение
	*/
	QString getMyCurrentIP();
	/**
	*	\brief Создает графический эффект обводки текста белым цветом с тенью
	*	\return Объект графического эффекта
	*/
	QGraphicsDropShadowEffect* getTextShadowEffect();
	/**
	*	\brief Отображение строки
	*	\param str - исходная строка
	*	\param hexformat - флаг выдачи целых чисел в hex(по умолчанию отключено)
	*	\return Строку в изменненном формате
	*/
	QString displayString(const QString& str, bool hexformat = false); 
	//QString unicodeStrFromConsole();
	/**
	*	\brief Вывод в меню командной строки
	*	\param str - исходная строка
	*/
	void strToConsole(QString str);
	/**
	*	\brief Возвращает дату и время в формате - "год.месяц.день_час.минута.секунда"
	*	\return Дату и время в заданном формате
	*/
	QString getCurDT();
	/**
	*	\brief Возвращает полный путь
	*	\param path - исходный путь
	*/
	QString fullPath(QString path);
	void showWaitMsg(QWidget* widg, QString text);
}

#endif