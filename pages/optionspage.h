#ifndef OPTIONSPAGE_H
#define OPTIONSPAGE_H
//#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../client_options.h"

///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"

class MyOptions: public QGroupBox
{
public:
	MyOptions(ClientOptions* options, QWidget* parent=0): QGroupBox(parent), op(options)
	{};
	virtual void save() = 0;
	virtual void load() = 0;
protected:
	ClientOptions* op;
};

class MyPathEditor : public QGroupBox
{
    Q_OBJECT
public:
	enum pathType {DIR_PATH = 0, FILE_PATH};
    MyPathEditor(QString msg, pathType _type = DIR_PATH, QWidget* parent =0);
	void setPath(QString path)
	{
		line_edit->setText(path);
	}
    QString getPath()
    {
        return line_edit->text();
    }
	void setFilesFilter(QString filter);
private:
	QString files_filter;
	pathType path_type;
    QLabel* label;
    QLineEdit* line_edit;
    QPushButton* browse_btn;
private slots:
	bool browse();
	void validate();
};

class ROMCBKLoader : public QPushButton
{
	Q_OBJECT
public:
	ROMCBKLoader(QString out_path, QWidget* parent=0);
private slots:
	void load();
private:
	QString path;
};

/**
 *!\class AutoPage
 *	\brief Механизм управления страницей автоматического режима
 *	
 */
class OptionsPage: public base_page
{
	Q_OBJECT
public:
	///Конструктор класса AutoPage
	OptionsPage(ClientOptions* options, QWidget* parent=0);
	~OptionsPage(){}
private:
	ClientOptions* op;
	QTabWidget* tab_w;
public slots:
	void saveAllOptions();
	void updateAllOptions();
signals:
	void hotkeysChanged();
};



#endif