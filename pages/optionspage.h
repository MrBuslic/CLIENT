#ifndef OPTIONSPAGE_H
#define OPTIONSPAGE_H
#include "base_page.h"
#include <QScriptEngine>
#include <QScriptEngineDebugger>
#include "../client_options.h"


class MySrvChooseDialog : public QDialog
{
	Q_OBJECT
public:
	MySrvChooseDialog(ClientOptions* options, QWidget* parent = 0) : QDialog(parent), op(options)
	{
		
		setWindowFlags(Qt::SubWindow);
		
		QLabel* lab = new QLabel("Выберите конфигурацию:");
		QVBoxLayout* v_lay = new QVBoxLayout(this);
		v_lay->addWidget(lab);
		QHBoxLayout* h_lay = new QHBoxLayout;
		makeSrvGroupsBox();
		makeSrvCheckButtons();
		accept_btn = new QPushButton("Подтвердить");
		reject_btn = new QPushButton("Отмена");
		
		h_lay->addWidget(srvGroupsBox);
		h_lay->addWidget(srvCheckButtonsBox);
		v_lay->addLayout(h_lay);
		show_dial_cb = new QCheckBox(this);
		show_dial_cb->setText("больше не выводить сообщение");
		QHBoxLayout* h_lay2 = new QHBoxLayout;
		v_lay->addWidget(show_dial_cb, 0, Qt::AlignLeft);
		h_lay2->addWidget(reject_btn, 0, Qt::AlignLeft);
		h_lay2->addWidget(accept_btn, 0, Qt::AlignRight);
		v_lay->addLayout(h_lay2);
		connect(radio1, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(radio2, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(radio3, SIGNAL(clicked()), this, SLOT(changeGroup()));
		connect(accept_btn, SIGNAL(clicked()), this, SLOT(accept()));
		connect(reject_btn, SIGNAL(clicked()), this, SLOT(reject()));

		cur_rb = radio1;
		radio1->setChecked(true);
		radio1->click();
	}
	void saveChoosenServers()
	{
		op->set(ClientOptions::SHOW_KITS, !show_dial_cb->isChecked());

		QString tmp = "";


		if(checkBox1->isChecked())
			tmp += ",1";

		if(checkBox2->isChecked())
			tmp += ",2";

		if(checkBox3->isChecked())
			tmp += ",3";
		
		if(tmp.left(1) == ",")
			tmp.remove(0, 1);

		op->set(ClientOptions::MAIN_SERVERS, tmp);
		
		tmp = "";

		if(checkBox4->isChecked())
			tmp += ",MON";

		if(checkBox5->isChecked())
			tmp += ",MBK07";

		if(tmp.left(1) == ",")
			tmp.remove(0, 1);

		QString text = cur_rb->text();
		op->set(ClientOptions::CURRENT_KIT, cur_rb->text());
		op->set(ClientOptions::ADDITIONAL_SERVERS, tmp);
	}
	void startKit(QString kit)
	{
		show_dial_cb->setChecked(true);
		QList<QRadioButton *> rbList = findChildren<QRadioButton *>();
		if(!rbList.isEmpty())
		{
			auto itr = std::find_if(rbList.begin(), rbList.end(), [kit](QRadioButton * rb){return (rb->text() == kit);});
			if(itr !=rbList.end())
			{
				if(kit == "Другой")
				{
					QStringList btns_list = op->get(ClientOptions::ANOTHER_KIT_SERVS).toString().split(",");
					foreach(QString str, btns_list)
					{
						int num = str.toInt();
						if((num > 0) && (num < chb_list.count()))
							chb_list.at(num)->setChecked(true);
					}
				}
				(*itr)->click();
				cur_rb = (*itr);
			}
		}
	}
private:
	QRadioButton* cur_rb;
	ClientOptions* op;
	QRadioButton* radio1;
	QRadioButton* radio2;
	QRadioButton* radio3;
	QList<QCheckBox*> chb_list;
	QCheckBox* checkBox1;
	QCheckBox* checkBox2;
	QCheckBox* checkBox3;
	QCheckBox* checkBox4;
	QCheckBox* checkBox5;
	QGroupBox* srvGroupsBox;
	QGroupBox* srvCheckButtonsBox;
	QCheckBox* show_dial_cb;
	QPushButton* accept_btn;
	QPushButton* reject_btn;
	void makeSrvGroupsBox()
	{
		srvGroupsBox = new QGroupBox(this);
		srvGroupsBox->setTitle("Комплекты МКПА:");
		radio1 = new QRadioButton(this);
		radio1->setText("БКУПИ");
		radio2 = new QRadioButton(this);
		radio2->setText("МЦА");
		radio3 = new QRadioButton(this);
		radio3->setText("Другой");
		
		QVBoxLayout *vbox = new QVBoxLayout;
		vbox->addWidget(radio1);
		vbox->addWidget(radio2);
		vbox->addWidget(radio3);
		vbox->addStretch(1);
		srvGroupsBox->setLayout(vbox);
	}
	void makeSrvCheckButtons()
	{
		srvCheckButtonsBox = new QGroupBox(this);
		srvCheckButtonsBox->setTitle("Сервера:");
		srvCheckButtonsBox->setFlat(true);
		checkBox1 = new QCheckBox(this);
		checkBox1->setText("Сервер №1");
		checkBox2 = new QCheckBox(this);
		checkBox2->setText("Сервер №2");
		checkBox3 = new QCheckBox(this);
		checkBox3->setText("Сервер №3");
		checkBox4 = new QCheckBox(this);
		checkBox4->setText("Монитор");
		checkBox5 = new QCheckBox(this);
		checkBox5->setText("РМ МБК07");

		QVBoxLayout *vbox = new QVBoxLayout;
		vbox->addWidget(checkBox1);
		vbox->addWidget(checkBox2);
		vbox->addWidget(checkBox3);
		vbox->addWidget(checkBox4);
		vbox->addWidget(checkBox5);
		vbox->addStretch(1);
		srvCheckButtonsBox->setLayout(vbox);
		connect(checkBox1, SLOT(clicked(bool)), checkBox5, SLOT(setChecked(bool)));
		connect(checkBox1, SLOT(clicked(bool)), checkBox5, SLOT(setEnabled(bool)));
	}
public slots:
	void changeGroup()
	{
		if(radio1->isChecked())
		{
			checkBox1->setChecked(true);
			checkBox2->setChecked(true);
			checkBox3->setChecked(false);
			checkBox4->setChecked(true);
			checkBox5->setChecked(true);
			srvCheckButtonsBox->setEnabled(false);
			cur_rb = radio1;
		}
		if(radio2->isChecked())
		{
			checkBox1->setChecked(true);
			checkBox2->setChecked(true);
			checkBox3->setChecked(true);
			checkBox4->setChecked(true);
			checkBox5->setChecked(true);
			srvCheckButtonsBox->setEnabled(false);
			cur_rb = radio2;
		}
		if(radio3->isChecked())
		{
			srvCheckButtonsBox->setEnabled(true);
			cur_rb = radio3;
		}
	}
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
signals:
	/**
	*	\brief Сигнал об изменении быстрых клавиш
	*/
	void hotkeysChanged();
};



#endif