#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>
#include "common_functions/instruments.h"
#include "additional_thread/execThread.h"

class ask_reconnect : public QDialog
{
	Q_OBJECT

public:
	ask_reconnect(QWidget* parent = 0, QString msg = ""): QDialog(parent)
	{	
		setFont(instruments::firstFont());
		setWindowTitle(QString("Нет соединения с ")+msg+QString("ом"));
		continue_btn = new QPushButton("Продолжить",this);
		reconnect_btn = new QPushButton("Переподключиться",this);
		cancel_btn = new QPushButton("Выход из программы",this);
		msg_label = new QLabel(QString("Нет соединения с ")+msg+QString("ом. Нажмите продолжить для локальной работы"),this);
		QVBoxLayout* main_layout = new QVBoxLayout;
		QHBoxLayout* btns_layout = new QHBoxLayout;
		btns_layout->addWidget(reconnect_btn);
		btns_layout->addWidget(continue_btn);
		btns_layout->addWidget(cancel_btn);
		main_layout->addWidget(msg_label);
		main_layout->addLayout(btns_layout);
		setLayout(main_layout);
		connect(continue_btn, SIGNAL(clicked()), this, SLOT(continue_btn_clicked()));
		connect(reconnect_btn, SIGNAL(clicked()), this, SLOT(accept()));
		connect(cancel_btn, SIGNAL(clicked()), this, SLOT(reject()));
	}
public slots:
	void continue_btn_clicked(){done(2);}
private:
	QPushButton* continue_btn;
	QPushButton* reconnect_btn;
	QPushButton* cancel_btn;
	QLabel* msg_label;
};

/**
 *!\class MyLoadImage
 *	\brief Стартовое окно ожидая подключения к серверу
 */
class MyLoadImage: public QDialog
{
	Q_OBJECT
public:
	/**
	 *	\brief Возврат указателя на главное диалоговое окно
	 *	\return Указатель на главное диалоговое окно
	 */
	///Конструктор класса MyLoadImage
	MyLoadImage():QDialog()
	{		
		QVBoxLayout * v_layout = new QVBoxLayout(this);

		lab = new QLabel(" Подключение к первому серверу...");
		lab->setFont(instruments::firstFont());
		lab->setAlignment(Qt::AlignHCenter);

		QLabel* label = new QLabel;

		QMovie *movie = new QMovie(":images/loading.gif");
		label->setMovie(movie);
		label->setAlignment(Qt::AlignHCenter);
		movie->start();

		v_layout->addWidget(lab);
		v_layout->addWidget(label);
		
		setWindowFlags(Qt::FramelessWindowHint);
		setAttribute(Qt::WA_TranslucentBackground);

	}
private:
	///Титульная строка главного диалогового окна
	QLabel* lab;
public slots:
		/**
	 *	\brief Задание титульной строки
	 *	\param newText - новый текст титульной строки
	 */
	void setLabelText(QString newText)
	{
		lab->setText(newText);
	}
	/**
	*	\brief Обработка запроса на переподключение
	*	\param service_name - имя сервиса, соединение к которому закончилось ошибкой
	*/
	void slotAskReconnect(int* ret_code, QString service_name)
	{
		*ret_code  = ask_reconnect(0,service_name).exec();
		SetEvent(ITCObject::Instance().connectToServer);
	}
	void slotQueryOption(bool* flag, QString msg)
	{
		QMessageBox msgBox;
		msgBox.addButton("Да",QMessageBox::AcceptRole);
		msgBox.addButton("Нет",QMessageBox::RejectRole);
		msgBox.setText(msg);
		msgBox.setFont(instruments::firstFont());
		*flag = (bool)msgBox.exec();
		SetEvent(ITCObject::Instance().connectToServer);
	}
};

#endif