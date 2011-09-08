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
	QTime tmp_time;
	bool isNormal;
	QStringList dataListForProtocol;
	QScriptEngineDebugger* debugger;
	QScriptEngine* engine;
	///Очередь процессов на исполнение
	QList<CProcess*> processQueue;
	///Настройка графического интерфейса страницы
	AutoPage_ui ui;
	///Таймер запуска исполнения процессов
	QTimer* exe_timer;
	///Таймер с интервалом в 1 секунду (для обновления времени задержки)
	QTimer* update_timer;
	void createDebugger();
	void makeAutoProtocolFile(const QString& processName);
signals:
	void goToEditorPage(QString pageName,const QStringList& filesList);
	void setButtonsStatus(bool status);
	void debugStatusChanged(bool status);
	void updateRadioState();
public slots:
	void finishComExec(bool stopped);
	/**
	*	\brief Функция обновления времени задержки директивы 
	*/
	void updateCommandDelayTime();
	void serverError(const QString& error);
	/**
	*	\brief Функция исполнения директивы
	*/
	void executionFile();
	void updateLogsMode(QString text);
	void setDebugStatus();
	void debuggerFile(const QString& fileName);
	/**
	*	\brief Функция обработки нажатия кнопки "Выполнить"
	*/
	void exec_btn_clicked();
	/**
	*	\brief Функция постановки директивы в очередь
	*/
	void add_btn_clicked();
	/**
	*	\brief Функция очистки очереди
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