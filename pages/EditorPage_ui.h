#include <QtCore>
#include <QtGui>
#include <Qsci/qsciscintilla.h>
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexerjavascript.h>
#include <Qsci/qsciapis.h>
#include <Qsci/qsciprinter.h>
#include "../common_functions/instruments.h"
#include "../searchwindow/searchwindow.h"
#include "../client_options.h"
#include "../logs/logwidget_ui.h"
/**
 *!\class EditorPage_ui
 *	\brief Реализация интерфейса пользователя страницы редактора
 *	
 *	
 */
class EditorPage_ui
{
public:
	/**
	*	\brief Конструктор класса EditorPage_ui
	*	\param parent - родительский графический объект
	*/
	EditorPage_ui(QWidget *parent = 0);
	~EditorPage_ui();
	/**
	 *	\brief Настройка графического интерфейса
	 *	Создаются все графические элементы управления. Производится настройка размеров и поведения.
	 *	\param options - настройки программы
	 */
	void setUpDialog(const ClientOptions* options);
	/**
	 *	\brief Исполнение текущего редактируемого файла
	 */
	void execute();
	/**
	 *	\brief Прерывание исполнения текущего редактируемого файла
	 */
	void stop();
	/**
	 *	\brief Доступность исполнения и отладки редактируемых файлов
	 *	\param enable - флаг доступности(по умолчанию включен)
	 */
	void enableExecAndDebug(bool enable = true);
	/**
	 *	\brief Принудительное блокирование/разблокирование исполнения и отладки редактируемых файлов
	 *	\param available - флаг блокировки
	 */
	void availableExec(bool available);
	/**
	 *	\brief Смена вкладки с редактируемыми файлами
	 */
	void changeTab();
	/**
	*	\brief Показ меню поиска и замены
	*/
	void showFindReplaceWidget();
	/**
	*	\brief Поиск в тексте
	*/
	void findText();
	/**
	*	\brief Одиночная замена текста
	*/
	void replaceText();
	/**
	*	\brief Замена текста по всему файлу
	*/
	void replaceAll();
	/**
	*	\brief Возвращает количество открытых файлов в редакторе
	*	\return Количество открытых файлов в редакторе
	*/
	int getTextEditorsCount()
	{
		return textEditors.count();
	}
	/**
	*	\brief Смена текущей редактируемой вкладки редатора
	*	\param i - номер вкладки
	*	\return Флаг успешности смены вкладки
	*/
	bool setCurrentEditor(int i);
	/**
	 *	\brief Вывод сообщения с предложением сохранить файл,если файл не был сохранен после последних изменений
	 *	\return Результат подтверждения
	 */
	bool maybeSave();
	/**
	 *	\brief Создание списка ошибок
	 */
	void makeErrorList();
	/**
	 *	\brief Привязка списка ошибок к имени файла
	 *	\param fileName - имя файла
 	 *	\param errors - список ошибок
	 */
	void setFileErrors(const QString& fileName, const QStringList& errors)
	{
		strMap.insert(fileName,errors);
	}
	/**
	 *	\brief Очистка списка ошибок файла
	 *	\param fileName - имя файла
	 */
	void removeFileErrors(const QString& fileName)
	{
		strMap.remove(fileName);
	}
	/**
	 *	\brief Возврат имени текущего редактируемого файла
	 *	\return Имя текущего редактируемого файла
	 */
	QString getCurrentFileName();
	/**
	 *	\brief Создание пустого файла
	 */
	void newFile();
	/**
	 *	\brief Сохранение файла на диск
	 */
    bool save();
	/**
	 *	\brief Сохранение файла под новым именем
	 */
    bool saveAs();
	/**
	 *	\brief Загрузка содержимого файла в редактор
	 *	\param file - указатель на объект файла
	 */
	void loadFile(QFile* file);
	/**
	*	\brief Подсветка изменения файла после последнего сохранения
	*/
    void documentWasModified();
	/**
	*	\brief Смена вкладки
	*	\param index - номер вкладки
	*/
	void tabChanged(int index);
	/**
	 *	\brief Закрытие вкладки
	 *	\param index - номер вкладки
	 */
	 bool closeTab(int index);
	/**
	 *	\brief Возврат указателя на текущий редактор
	 *	\return Указатель на текущий редактор
	 */
	QsciScintilla* getCurrentTextEditor();
	/**
	 *	\brief Подключение обработчиков сигналов редактора
	 */
	void setConnectsToEditor();
	/**
	 *	\brief Перевод курсора на место ошибки
	 *	Переход происходит после нажатия на строку из списка ошибок
	 *	\param line - номер строки
	 *	\param column - номер символа в строке
	 */
	void setCursorErrorLine(int line, int column);
	/**
	 *	\brief Выставление активного состояния панели интсрументов
	 */
	void setFocusTB()
	{
		tab_widget->setFocus();
	}
	/**
	*	\brief Отображение/блокирование вывода сообщений
	*	Основная задача блокировать вывод сообщений неактивной вкладки окна вывода сообщений и отобажать сообщения если вкладка 
	*	\param show - флаг отображения сообщений
	*/
	void showLogs(bool show);
	/**
	*	\brief Смена вкладки нижней панели отображения ошибок и сообщений
	*	\param index - номер вкладки
	*/
	void logTabChanged(int index);
	/**
	*	\brief Возваращает флаги параметров проверки
	*	\return Флаги параметров проверки
	*/
	int getCheckerFlags();
	//Флаг состояния остановки исполнения до принудительной блокировки
	bool previous_stop_state;
	///Флаг состояния исполнения и отладки до принудительной блокировки
	bool previous_exec_state;
	void updateWordWrap(bool checked);
	void updateEditorFont();
	void setExecFlag(bool flag)
	{
		executing = flag;
	}
private:
	bool executing;
	//Вкладки нижней панели отображения ошибок и сообщений
	QTabBar* tbr;
	///Открепляемый графический элемент отображения сообщений
	MyDockWidget* log_dock;
	///Панель отображения списка ошибок
	QDockWidget* error_dock;
	///Флаг блокировки исполнения
	bool block_exe;
	///Окно упраления списком сообщений
	LogWindow* log_w;
	///Настройки программы
	const ClientOptions* op;
	///Главное окно
	QWidget* host_widget;
	///Тип таблица связи имен файлов и с ошибками
	QMap<QString, QStringList> strMap;
	///Список ошибок
	QListView* errorList;
    ///Модель элементов списка ошибок
	QStandardItemModel* error_model;
	/**
	*	Меню "Файл" 
	*	Состоит из следующих элементов:
	*	- Новый(Создать новый файл)
	*	- Открыть(Oткрыть существующий файл)
	*	- Закрыть(Закрыть текущий файл)
	*	- Сохранить(Сохранить файл на диске)
	*	- Сохранить как(Сохранить файл под другим именем)
	*	- Выход(Выход из приложения)
	*	- Исполнить(Исполняет текущий файл)
	*	- Отладить (Запускает файл в отладчике)
	*	- Прервать (Прерывает исполнение файла)
	*/
    QMenu *fileMenu;
	/**
	*	Меню "Правка" 
	*	Состоит из следующих элементов:
	*	- Вырезать(Вырезать выделеннный текст в буфер)
	*	- Копировать(Скопировать выделеннный текст в буфер)
	*	- Вставить(Вставить содержимое буфера в текущее выделение)
	*	- Проверка(Проверить содержимое текущего файла на ошибки)
	*	- Поиск(Поиск в файле)
	*/
    QMenu *editMenu;
	QMenu *viewMenu;
	///Панель инструментов с элементами меню "Файл"
    QToolBar *fileToolBar;
	///Панель инструментов с элементами меню "Правка"
    QToolBar *editToolBar;
	///Лексический анализатор С++
    //QsciLexerCPP *lexer_cpp;
	///Лексический анализатор JS
    QsciLexerJavaScript *lexer_javascript;
	///Интерфейс прикладного программирования С++
  //  QsciAPIs *api_cpp;
	///Интерфейс прикладного программирования JS
    QsciAPIs *api_javascript;
	///Набор редакторов кода. По одному на каждую вкладку с файлом.
	QList<QsciScintilla*> textEditors;
	///Список имен файлов, открытых в редакторах
    QStringList filenames;
	///Список отображаемых имен файлов,  в редакторах
    QStringList show_filenames;
	///Главное управляющее окно
	QMainWindow* main;
	///Операция создания нового файла
	QAction *newAct;
	///Операция открытия существующего файл
    QAction *openAct;
	///Операция закрытия текущего файл
    QAction *closeAct;
	///Операция сохранения файла на диске
    QAction *saveAct;
	///Операция сохранения файла под другим именем
    QAction *saveAsAct;
	///Операция вырезки выделенного текста в буфер
    QAction *cutAct;
	///Операция копирования выделенного текста в буфер
    QAction *copyAct;
	///Операция вставки содержимого буфера в текущее выделение
    QAction *pasteAct;
	///Операция проверки содержимого текущего файла на ошибки
	QAction *checkAct;
	///Операция поиска в файле
	QAction *findAct;
	///Операция исполнения файла
	QAction *execAct;
	///Операция отладки файла
	QAction *debugAct;
	///Операция прерывания исполнения файла
	QAction *stopAct;
	///Операция печати файла
	QAction *printAct;
	///Параметр проверки на неиспользуемые переменные
	QAction* unusedAct;
	///Параметр проверки на необъявленные переменные
	QAction* undefAct;
	QAction* wordwrapAct;
	///Вкладки с редактируемыми файлами
	QTabWidget *tab_widget;
	///Текущий индекс редактора
    int cur_editor;
	///Меню поиска и замены
	FindReplaceWidget* find_replace_w;
	/**
	 *	\brief Создание операций
	 */
    void createActions();
	/**
	 *	\brief Создание меню
	 */
    void createMenus();
	/**
	 *	\brief Создание панелей инструментов
	 */
    void createToolBars();
	/**
	 *	\brief Создание строки текущего состояния
	 */
    void createStatusBar();
	/**
	 *	\brief Сохранение файла
	 *	\param fileName - имя файла
	 *	\return Успешность операции сохранения
	 */
    bool saveFile(const QString &fileName);
	/**
	 *	\brief Задание текущего файла
	 *	Переключается на открытый файл с таким именем, иначе создается пустой файл
	 *	\param fileName - имя файла
	 */
    void setCurrentFile(const QString &fileName);
	/**
	 *	\brief Выдает имя файла с символом модификации "*", если он изменялся после сохранения
	 *	\param fileName - имя файла
	 *	\return Новое имя файла
	 */
    QString formDisplayFile(const QString &fileName);
	/**
	 *	\brief Возврат имени файла по его полному имени
	 *	\param fullFileName - полное имя файла
	 *	\return Имя файла
	 */
    QString strippedName(const QString &fullFileName);
	/**
	 *	\brief Загрузка списка доступных функций в интерфейсе прикладного программирования JS
	 */
    void load_java_api();
	/**
	 *	\brief Создание редактора
	 */
    void create_editor();
	/**
	 *	\brief Отключение операций
	 */
	void disableActs();
	/**
	 *	\brief Начало поиска искомого текста
	 *	\param text - искомый текст
	 *	\param from_start - флаг начала поиска с начала файла(по умолчанию выключен)
	 *	\return Флаг успешности поиска
	 */
	bool doFind(QString text, bool from_start = false);
};