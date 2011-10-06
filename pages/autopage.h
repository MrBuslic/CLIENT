#ifndef AUTOPAGE_H
#define AUTOPAGE_H

#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>

class AutoPage: public base_page
{
	Q_OBJECT
public:
	AutoPage(QWidget* parent=0);
private:
	///Подтверждение выполнения команды
	bool noNotification;
	QObject* parentPtr;
	bool executed;
	bool isNormal;
	int ec_ind;
	QStringList dataListForProtocol;
	QScriptEngineDebugger* debugger;
	QScriptEngine* engine;
	///Очередь процессов на исполнение
	QList<CProcess*> debugQueue;
	///Очередь процессов на исполнение
	QList<CProcess*> processQueue;
	///Настройка графического интерфейса страницы
	AutoPage_ui ui;
	///Таймер запуска исполнения процессов
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	void makeAutoProtocolFile(const QString& processPathe);
	void createDebugger(QScriptEngine* eng);
	void addCommandsToDebugEngine();
signals:
	void changeButtonsStatus(bool status);
	void debugStatusChanged(bool status);
	void changeExeBtnStatus();
public slots:
	void restartDebugger();
	void setDebuggerBlock(bool block);
	void exeTimeChanged(int row);
	void finishComExec(bool stopped);
	/**
	*	\brief Функция обновления времени задержки директивы 
	*/
	void updateCommandDelayTime();
	void serverError(const QString& error);
	void inputValue(const QString& text, const QString& name, const QString& reg_lim);
	void makeProcess(QString name,QString path);
	void startExeProcess();
	void executionFile();
	void updateTree();
	void setDebugStatus();
	void debuggerFile(const QString& fileName);
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*/
	void exe_btn_clicked();
	/**
	*	\brief Функция постановки директивы в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция очистки очереди
	*/
	void del_btn_clicked();
	/**
	*	\brief Функция удаления всех директив из очереди
	*/
	void clear_btn_clicked();
	/**
	*	\brief Функция проверки скриптов
	*	Передает список файлов редатору и переходит на страницу с ним
	*/
	void check_btn_clicked();
	/**
	*	\brief Функция удаления директивы из очереди
	*/
	void debug_btn_clicked();
	/**
	*	\brief Функция обработки двойного нажатия на элемент списка модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void recent_list_item_doubleclicked(const QModelIndex &index);
	void recent_list_item_clicked(const QModelIndex &index);
	/**
	*	\brief Функция обработки двойного нажатия на элемент дерева модулей
	*	\param index - ссылка на индекс в модели средства отображения
	*/
	void tree_item_doubleclicked(const QModelIndex &index);
	void tree_item_clicked(const QModelIndex &index);
	void addLineToProtocolList(QString line);
};



#endif