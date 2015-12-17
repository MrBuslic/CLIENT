#ifndef OPTIONSPAGE_H
#define OPTIONSPAGE_H
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../client_options.h"
#include <QRadioButton>
#include <QDoubleSpinBox>
#include <QFileDialog>

class SRV_KIT : public QObject
{
	Q_OBJECT
public :
	SRV_KIT(QString name, int _num) : num(_num)
	{
		rb = new QRadioButton(name);
		connect(rb, SIGNAL(clicked()), this, SLOT(makeBtnClickSignal()));
	}
	QRadioButton* getRB()
	{
		return rb;
	}
	QList<QCheckBox*> getCBList()
	{
		return cb_list;
	}
	void setCheckBoxes(QList<QCheckBox*> list)
	{
		cb_list = list;
	}
private:
	int num;
	QList<QCheckBox*> cb_list;
	QRadioButton* rb;
signals:
	void kit_selected(int _num);
public slots:
	void makeBtnClickSignal()
	{
		emit kit_selected(num);
	}
};

class MySrvChooseDialog : public QDialog
{
	Q_OBJECT
public:
	MySrvChooseDialog(ClientOptions* options, QWidget* parent = 0);
	void saveChoosenServers();
	void startKit(QString kit);
private:
	QList<SRV_KIT*> kit_list;
	SRV_KIT* cur_kit;
	ClientOptions* op;
	QList<QCheckBox*> chb_list;
	QGroupBox* srvGroupsBox;
	QGroupBox* srvCheckButtonsBox;
	QCheckBox* show_dial_cb;
	QPushButton* accept_btn;
	QPushButton* reject_btn;
	void makeSrvGroupsBox();
	void makeSrvCheckButtons();
	void addKit(QString name, QList<QCheckBox*> list);
	QCheckBox* addSrvCB(QString name, QString data, bool is_main = true);
public slots:
	void changeGroup(int num);
};

/**
 *!\class MyOptions
 *	\brief Базовый класс страниц с настройками
 *	
 *	Базовый класс предназначен для работы с настройками программы. Эта функциональность реализована с помощью функций save(), load().
 */
class MyOptions: public QGroupBox
{
public:
	/*
	*	\brief	Конструктор класса MyOptions
	*	\param options - настройки программы
	*	\param parent - родительский графический элемент
	*/
	MyOptions(ClientOptions* options, QWidget* parent = 0): QGroupBox(parent), op(options)
	{};
	 /**
	 *	\brief Сохранение настроек в файл
	 */
	virtual void save() = 0;
	 /**
	 *	\brief Загрузка настроек из файла
	 */
	virtual void load() = 0;
protected:
	///Настройки программы
	ClientOptions* op;
};

class FramesPathEditor : public QGroupBox
{
	Q_OBJECT
public:
	FramesPathEditor(QWidget* parent = 0);
	QString getPath()
    {
		try
		{
			return line_edit->text();
		}
		CATCH_EXCEPTION("MyPathEditor::getPath()");
		return "";
    }
	void setPath(QString path)
	{
		try
		{
			line_edit->setText(path);
		}
		CATCH_EXCEPTION("FramesPathEditor::setPath()");
	}
private:
	QLabel* label;
	///Полев вода пути
    QLineEdit* line_edit;
	QString prev_path;
public slots:
	void validate();
};

/**
 *!\class MyPathEditor
 *	\brief Графический элемент редактирования пути, как через поле ввода так и через диалог
 *	
 */
class MyPathEditor : public QGroupBox
{
    Q_OBJECT
public:
	/** 
	*	Тип пути: DIR_PATH - директория; FILE_PATH - файл.
	*/
	enum pathType {DIR_PATH = 0, FILE_PATH};
	/**
	*	\brief Конструктор класса MyPathEditor
	*	\param msg - описание
	*	\param m_type - тип пути(файл/директория)
	*	\param parent - родительский графический объект
	*/
    MyPathEditor(QString msg, pathType _type = DIR_PATH, QWidget* parent = 0);
	/**
	 *	\brief Задает путь до файла/директории
	 *	\param path - путь до файла/директории
	 */
	void setPath(QString path)
	{
		try
		{
			line_edit->setText(path);
		}
		CATCH_EXCEPTION("MyPathEditor::setPath()");
	}
	/**
	 *	\brief Выдает путь до файла/директории
	 *	\return Путь до файла/директории
	 */
    QString getPath()
    {
		try
		{
			return line_edit->text();
		}
		CATCH_EXCEPTION("MyPathEditor::getPath()");
		return "";
    }
	/**
	 *	\brief Задает фильтр на отображаемые в диалоге файлы
	 *	\param filter - фильтр
	 */
	void setFilesFilter(QString filter);
private:
	///Фильтр
	QString files_filter;
	///Текущий тип пути
	pathType path_type;
	///Поле отображения описания
    QLabel* label;
	///Полев вода пути
    QLineEdit* line_edit;
	///Кнопка вызова окна диалога выбора пути
    QPushButton* browse_btn;
private slots:
	/**
	 *	\brief Выдает результат успешности выбора из диалога пути
	 *	\return Успешности выбора
	 */
	bool browse();
	/**
	 *	\brief Проверка на существование заданного пути
	 */
	void validate();
};

/**
 *!\class ROMCBKLoader
 *	\brief Загрузчик rom-файлов на сервер
 *	
 */
class ROMCBKLoader : public QPushButton
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса ROMCBKLoader
	*	\param out_path - путь до директории сервера
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	ROMCBKLoader(QString out_path, ClientOptions* options, QWidget* parent = 0);
private slots:
	/**
	*	\brief Загрузка rom-файла на сервер
	*	Выбор загружаемого файла, осуществляется с помощью диалога
	*/
	void load();
private:
	///Настройки программы
	ClientOptions* op;
	///Путь до директории сервера
	QString path;
};

/**
 *!\class OptionsPage
 *	\brief Механизм управления страницей настроек
 *	
 */
class OptionsPage: public base_page
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса OptionsPage
	*	\param options - настройки программы
	*	\param parent - родительский графический объект
	*/
	OptionsPage(ClientOptions* options, QWidget* parent = 0);
private:
	QString f_path;
	///Настройки программы
	ClientOptions* op;
	///Главная панель закладок с настройками
	QTabWidget* tab_w;
public slots:
	///Сохранение всех параметров в файл
	void saveAllOptions();
	///Загрузка всех параметров из файла
	void updateAllOptions();
	void openLogFile();
	void showCurrentKit();
};



#endif