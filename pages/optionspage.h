#ifndef OPTIONSPAGE_H
#define OPTIONSPAGE_H
//#include "AutoPage_ui.h"
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>

class MyPathEditor : public QGroupBox
{
    Q_OBJECT
public:
    MyPathEditor(QString msg, QString default_path = "", QWidget* parent =0) :QGroupBox(parent), dial_msg(msg)
    {
        QHBoxLayout* h_layout = new QHBoxLayout(this);
        label = new QLabel(msg);
        line_edit = new QLineEdit(default_path);
        browse_btn = new QPushButton("Обзор");
        line_edit->setText(default_path.isEmpty() ? QDir::currentPath() : default_path);
        h_layout->addWidget(label);
        h_layout->addWidget(line_edit);
        h_layout->addWidget(browse_btn);
        connect(browse_btn, SIGNAL(clicked()), this, SLOT(browse()));
    }
    QString getPath()
    {
        return line_edit->text();
    }
private:
    QLabel* label;
    QLineEdit* line_edit;
    QPushButton* browse_btn;
    QString dial_msg;
private slots:
  void browse()
    {
        QString directory = QFileDialog::getExistingDirectory(this,dial_msg, instruments::fullPath(line_edit->text()));
        if (!directory.isEmpty())
          line_edit->setText(directory);
    }
};


///Список сокращений
///МИИП - мехнизм исполнения интерпретируемой программы
///ИОК - программа \"Информационное обеспечение контроля (испытаний) БКУПИ\"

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
	QGroupBox* mainOptions;
	QGroupBox* netOptions;
	QGroupBox* DBOptions;
	void makeDBOptions();
	void makeMainOptions();
	void makeNetOptions();
};



#endif