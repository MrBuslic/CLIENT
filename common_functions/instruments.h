#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>
#include <QStandardItem>
#include <QTreeWidgetItem>
#include <QGraphicsDropShadowEffect>
namespace instruments{
	/**
	*	\brief Перевод массива в строку
	*	\param list - массив данных
	*	\return Строка с данными массива
	*/
	QString variantListToString(const QVariantList& list);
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
	*	\brief Возврат первого шаблона шрифта
	*	\return Шаблон шрифта
	*/
	QFont firstFont();
	/**
	*	\brief Поиск элемента по имени в дереве
	*	\param item - корневой элемент поиска
	*	\param processName - имя элемента
	*	\return Указатель на элемент
	*/
	QStandardItem* findTreeItem(QStandardItem* item,const QString& processName);
	/**
	*	\brief Создание сообщения протокола об успешности выполнения директивы и добавление его в протокол
	*	\param log_str - строка с именем директивы и её значения параметров
	*	\param res - результат выполнения
	*/
	void makeProtocolMessage(QString log_str, QVariant res);
	/**
	*	\brief Возврат имени названия страницы автоматического режима
	*	\return Название страницы автоматического режима
	*/
	QString autoPN();
	/**
	*	\brief Возврат имени названия страницы диалогового режима
	*	\return Название страницы диалогового режима
	*/
	QString dialPN();
	/**
	*	\brief Возврат имени названия страницы режима редактора
	*	\return Название страницы режима редактора
	*/
	QString editPN();
	/**
	*	\brief Возврат имени названия страницы режима архива
	*	\return Название страницы режима архива
	*/
	QString archPN();
	/**
	*	\brief Возврат пути от программы до директории с протоколами
	*	\return Путь от программы до директории с протоколами
	*/
	QString protocolsFullPath();
	/**
	*	\brief Возврат пути от программы до директории с файлами состояний устройств
	*	\return Путь от программы до директории с файлами состояний устройств
	*/
	QString getStatusLogDir();
	/**
	*	\brief Возврат имени коллекции(таблицы) БД, содержащей информацию
	*	\return Имени коллекции
	*/
	QString collectionName();
	QString getProcessDirPath();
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
	QVariant exe_com(const QString& name, const QString& head, const QVariantList& values=QVariantList(),const QString& show_values=QString(), bool logging=false);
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
	void setKeyBoardLanguage(QString lng);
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
	bool showAdvanceMsg(bool tested, bool& noNotification,QString text);
	/**
	*	\brief Перевод массива в объект скрипта
	*	\param list - массив данных
	*	\param eng - МИИП
	*	\return Строка с данными массива
	*/
	QScriptValue QVariantListToJsIntArray(QVariantList list,QScriptEngine* eng);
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
	QString QScriptValueToString(QScriptValue val);
	/**
	*	\brief Перевод значения в формате скрипта в строку
	*	\param val - данные
	*	\return Переведенное в строку значение
	*/
	QString getMyCurrentIP();
	/**
	*	\brief Выдает IP адрес данного компьютера
	*	\return IP адрес
	*/
	QString logsPath();
	QString protocolsPath();
	/**
	*	\brief Создает графический эффект обводки текста белым цветом с тенью
	*	\return Объект графического эффекта
	*/
	QGraphicsDropShadowEffect* getTextShadowEffect();
	QString displayString(const QString& str); 
	/**
	*	\brief Записывает путь до директории под заданным именем
	*	\param key - имя
	*	\param path - путь до директории
	*/
	void setPath(const QString& key, const QString& path);
	/**
	*	\brief Возвращает путь до директории по имени
	*	\param key - имя пути
	*	\return Путь до требуемой директории
	*/
	QString getPath(const QString& key);
	QString getPathSettingsFilePath();
	QString getClientSettingsFilePath();
	void makeDefaultClientSettings();
	//QString unicodeStrFromConsole();
	void strToConsole(QString str);
	QString getCurDT();
}

#endif