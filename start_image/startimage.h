#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>
#include "../common_functions/instruments.h"
#include "../additional_thread/execThread.h"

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
		lab->setFont(instruments::mainFont());
		lab->setAlignment(Qt::AlignHCenter);
		lab->setGraphicsEffect(instruments::getTextShadowEffect(Qt::white));

		QMovie* movie = new QMovie(":images/loading.gif");
		QLabel *label = new QLabel();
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
public slots:
		/**
	 *	\brief Задание титульной строки
	 *	\param newText - новый текст титульной строки
	 */
	void setLabelText(QString newText)
	{
		lab->setText(newText);
	}
};

#endif