#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtWidgets>
#include <QtCore>
#include "../common_functions/instruments.h"

/**
 *!\class MyLoadImage
 *	\brief Стартовое окно ожидая подключения к серверу
 */
class MyLoadImage: public QDialog
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса MyLoadImage
	*/
	MyLoadImage() : QDialog()
	{		
		QVBoxLayout * v_layout = new QVBoxLayout(this);

		lab = new QLabel(" Загрузка..."/*" Подключение к монитору..."*/);
		lab->setFont(instruments::mainFont());
		lab->setAlignment(Qt::AlignHCenter);
		lab->setGraphicsEffect(instruments::getTextShadowEffect(Qt::white));

		movie = new QMovie(":images/loading.gif");
		label = new QLabel();
		label->setMovie(movie);
		movie->start();

		v_layout->addWidget(lab);
		v_layout->addWidget(label, 0, Qt::AlignHCenter);
		v_layout->setMargin(0);

		setWindowFlags(Qt::FramelessWindowHint);
		setAttribute(Qt::WA_TranslucentBackground);
	}
private:
	///Титульная строка главного диалогового окна
	QLabel* lab;
	QMovie* movie;
	QLabel *label;
public slots:
		/**
	 *	\brief Задание титульной строки
	 *	\param newText - новый текст титульной строки
	 */
	void setLabelText(const QString& newText)
	{
		lab->setText(newText);
	}
	void start()
	{
		movie->start();
		show();
	}
	void stop()
	{
		movie->stop();
		hide();
	}
};

#endif