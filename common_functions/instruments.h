#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>
#include <QStandardItem>
#include <QTreeWidgetItem>
#include <QGraphicsDropShadowEffect>
#include "../additional_thread/exec_params.h"
#include "../tmp/modcompar.h"
#include "localSymbolTable.h"
#include "../client_options.h"


namespace instruments{
	/**
	*	Список параметров проверки: 
	*	UNDEF - неиспользуемые переменные
	*	UNUSED - необъявленные переменные 
	*/
	enum CheckOptions {UNDEF = 1, UNUSED = 2, SEMANTIC = 4};

// 	struct Var	//структура переменных
// 	{
// 		Var(QString _name= "", QString _type = "", std::vector<std::wstring> _value = std::vector<std::wstring>())
// 			: name(_name), type(_type), value(_value)
// 		{
// 		}
// 		QString name;
// 		QString type;
// 		std::vector<std::wstring> value;
// 	};
	/**
	*	Структура идентификаторов 
	*	name - имя идентификатора
	*	type - тип идентификатора
	*	value - значене(я) идентификатора
	*/
	static QList<Var> globalVars;	// Лист глобальных переменных
	/**
	*	\brief Очистка списка глобальных переменных
	*/
	void clearGlobal();
	/**
	*	\brief Преобразование данных в строку
	*	\param val - данные
	*	\param hexformat - флаг отображения целый чисел в шестнадцатиричном виде
	*	\return Строка с данными
	*/
	QString QVariantToString(const QVariant& val, bool hexformat);
	/**
	*	\brief Преобразование массива в строку
	*	\param list - массив данных
	*	\param hexformat - флаг отображения целый чисел в шестнадцатиричном виде(по умолчанию отключено)
	*	\return Строка с данными массива
	*/
	QString variantListToString(const QVariantList& list, bool hexformat = false);
	/**
	*	\brief Преобразование таблицы соответствия в список
	*	\param m_map - таблица соответствия
	*	\return Список данных таблицы
	*/
	QVariantList MapToList(const QVariantMap& m_map);
	/**
	*	\brief Проверка интерпретируемой программы на языке JS на ошибки
	*	\param fileName - имя файла
	*	\param flags - флаги параметров проверки
	*	\return Результат проверки
	*/
	QStringList checkFile(const QString& fileName, int flags = 0);
	/**
	*	\brief Проверка операторов и параметров на ошибки
	*	\param fileName - имя файла
	*	\param errorList - ошибки
	*	\return Результат проверки
	*/
	QStringList checkSemantic(const QString& fileName, QScriptEngine* eng, QStringList& errorList);
	QStringList checkSemantic2(const QString& fileName, QScriptEngine* eng, QStringList& errorList);
	/**
	*	\brief Проверка параметров массива
	*	\param vec - вектор с массивом
	*	\param iteratorVec - указатель на массив
	*	\param SymbolTable - указатель на таблицу символов
	*	\param errorList - ошибки
	*	\param err - флаг наличия ошибки
	*	\param CountRow - номер строки
	*	\param name - имя оператора
	*	\param etalon - эталон аргументов
	*	\return количество литералов. Нужно для смещения в векторе
	*/
	int checkMas(std::vector<std::wstring> vec, int iteratorVec, localSymbolTable* lst, std::vector<Var>& SymbolTable, QStringList& errorList, bool& err, int CountRow, QString name, com_param* etalon);
	/**
	*	\brief Проверка параметров массива в глобальном идентификаторе
	*	\param vec - вектор с массивом
	*	\param iteratorVec - указатель на массив
	*	\param errorList - ошибки
	*	\param err - флаг наличия ошибки
	*	\param CountRow - номер строки
	*	\param name - имя оператора
	*	\param etalon - эталон аргументов
	*	\return количество литералов. Нужно для смещения в векторе
	*/
	int checkGlobalMas(int ind, QStringList& errorList, bool& err, int CountRow, QString name, com_param* etalon);
	/**
	*	\brief Проверка элемента(массива) в массиве-массивов. Так же подходит для проверки параметров обчного массива.
	*	\param vec - вектора с оператором
	*	\param iteratorVec - указатель вектора с оператором
	*	\param SymbolTable - указатель на таблицу символов
	*	\param ParamNum - номер неверного параметра
	*	\param errorList - ошибки
	*	\param CountRow - номер строки
	*	\param name - имя оператора
	*	\param etalon - эталон аргументов
	*	\return смещённый указатель вектора с оператором
	*/
	int checkMasInMas(std::vector<std::wstring>& vec, int iteratorVec, localSymbolTable* lst, std::vector<Var>& SymbolTable, int ParamNum, QStringList& errorList, int CountRow, QString name,  com_param* etalon);
	/**
	*	\brief Поиск идентификатора в таблице символов
	*	\param SymbolTable - указатель на таблицу символов
	*	\return номер записи в таблице символов
	*/
	int findVarInTable(std::vector<Var>& SymbolTable, QString name);
	/**
	*	\brief Проверка аргументов оператора на граничные значения
	*	\param ParamType - тип аргумента
	*	\param ParamVal - значение аргумента
	*	\param etalon - эталон аргумента
	*	\return Результат проверки
	*/
	bool limitsValue(QString ParamType, QString ParamVal, com_param* etalon);
		/**
	*	\brief Обрезание "this." у идентификатора
	*	\param str - идентификатор
	*	\return Результат проверки
	*/
	QString noThis(QString str);
	/**
	*	\brief заполнение структуры идентификатора(кроме поля name)
	*	\param var - идентификатор
	*	\param vec - строка кода с переменной из редактора 
	*/
	void makeVar(Var* var, std::vector<std::wstring> vec);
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
	*	\brief Возврат главного шаблона шрифта
	*	\return Шаблон шрифта
	*/
	QFont editorFont();
	/**
	*	\brief Поиск элемента по имени в дереве
	*	\param item - корневой элемент поиска
	*	\param processName - имя элемента
	*	\param role - роль данных элемента
	*	\return Указатель на элемент
	*/
	QStandardItem* findTreeItem(QStandardItem* item, const QString& processName, int role = Qt::DisplayRole);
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
	*	- вызов диалога оператору с выбором пути продолжения выполнения
	*	- окончание тестирования устройства
	*	- начало тестирования устройства
	*	
	*	\param signal_obj - источник сигналов(Сервер)
	*	\param slot_obj - обработчик сигналов
	*/
	void makeConnectsToServer(QObject* signal_obj, QObject* slot_obj);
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
	*	\brief Задание картинки элемента дерева фильтров
	*	Выставляется картинка отвечающая новому состоянию
	*	Меняется старое состояние элемента на новое
	*	\param item - элемент дерева фильтров
	*	\param state - состояние фильтра
	*/
	void setFilterItemIcon(QTreeWidgetItem* item, bool state);
	/**
	*	\brief Вывод упращенного диалога с алтернативами "Да","Нет"
	*	\param title - титульная строка
	*	\param text - текст сообщения
	*	\return Результат выбора
	*/
	bool showSimpleMsg(QString title, QString text);
		/**
	*	\brief Вывод диалога с алтернативами "Да","Нет",с возможностью отключения повторного вывода
	*	и с информированием о проведении тестирования устройств
	*	При включении флага отмены повторного уведомления сообщени больше не выводиться
	*	Если тестирование небыло проведено то выводиться сообщение об отказе продолжения
	*	\param tested - флаг проведения тестирования
	*	\param noNotification - флаг отказа от повторного уведомления
	*	\param text - текст сообщения
	*	\param checkBox - флаг отображения кнопки подтверждения(по умолчанию включен)
	*	\return Результат выбора
	*/
	bool showAdvanceMsg(bool tested, bool& confirm_msg, QString text, bool checkBox = true);
	/**
	*	\brief Перевод данных из QVariant в формат скрипта
	*	\param val - данные
	*	\param eng - МИИП
	*	\return Данные в формате скрипта
	*/
	QScriptValue QVariantToScriptValue(QVariant val, QScriptEngine* eng);
	QVariant QScriptValueToVariant(QScriptValue val, QScriptEngine* eng);
	/**
	*	\brief Создает графический эффект тени текста
	*	\color - цвет тени
	*	\return Объект графического эффекта 
	*/
	QGraphicsDropShadowEffect* getTextShadowEffect(const QColor& color);
	/**
	*	\brief Отображение строки
	*	\param str - исходная строка
	*	\param hexformat - флаг отображения целый чисел в шестнадцатиричном виде(по умолчанию отключено)
	*	\return Строку в изменненном формате
	*/
	QString displayString(const QString& str, bool hexformat = true); 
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
	QString fullPath(const QString& path);
	/**
	*	\brief Отображение окна ожидания завершения операции
	*
	*	Изменяются настройки исходного графического элемента с целью отображения его в виде 
	*	окна с сообщением об ожидании процесса завершения операции
	*	
	*	\param widg - исходный графический элемент
	*	\param text - текст сообщения
	*/
	void showWaitMsg(QWidget* widg, QString text);
	int simpleMsgWithButtons(const QString& title, const QString& text, const QStringList& btns);
		/**
	*	\brief Ищет включения других файлов и исполняет их
	*	\param fileName - имя файла
	*	\param cur_dir - текущая директория
	*	\param files - список найденных на текущий момент файлов
	*	\param errors - список ошибок
	*	\param eng - указатель на исполнитель(по умолчанию 0), если задан, 
					файлы не только будут проверяться, но еще и исполняться
	*/
	bool fullFileCheck(const QString& fileName, const QString& cur_dir, QStringList& files, 
		QMap<QString, QStringList>& errors_map, QScriptEngine* eng = 0, int flags = 0, 
		const ClientOptions* op = 0);
	
}

// class localSymbolTable
// {
// public:
// 	localSymbolTable* Next;
// 	localSymbolTable* Prev;
// 	std::vector<instruments::Var> SymbolTable;
// 
// 	localSymbolTable(localSymbolTable *lst)
// 	{
// 		Next = NULL;
// 		Prev = lst;
// 	}
// 
// 	~localSymbolTable()
// 	{
// 		if( Prev )
// 			Prev->Next = NULL;
// 	}
// };
#endif