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
    MyPathEditor(QString msg, QWidget* parent =0);
	void setPath(QString path)
	{
		line_edit->setText(path);
	}
    QString getPath()
    {
        return line_edit->text();
    }
private:
    QLabel* label;
    QLineEdit* line_edit;
    QPushButton* browse_btn;
private slots:
	bool browse()
	{
		bool set_dir = false;
		QString directory = QFileDialog::getExistingDirectory(this, label->text(), instruments::fullPath(line_edit->text()));
		set_dir = !directory.isEmpty();
		if (set_dir)
			line_edit->setText(directory);

		return set_dir;
	}
	void validate();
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
};



#endif