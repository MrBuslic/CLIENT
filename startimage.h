#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>
#include "../common_functions/instruments.h"
/**
 *!\class MyLoadImage
 *	\brief Стартовое окно ожидая подключения к серверу
 */
class MyLoadImage
{
private:
	///Главное диалоговое коно
	QDialog*  startDialog;
	///Титульная строка главного диалогового окна
	QLabel* lab;
public:
	/**
	 *	\brief Возврат указателя на главное диалоговое окно
	 *	\return Указатель на главное диалоговое окно
	 */
	QWidget* getDialog(){return static_cast<QWidget*>(startDialog);}
	///Конструктор класса MyLoadImage
	MyLoadImage()
	{
		startDialog = new QDialog(0,Qt::SplashScreen);
			
		QVBoxLayout * v_layout = new QVBoxLayout(startDialog);

		lab = new QLabel("Подключение к монитору МКО");
		lab->setFont(instruments::firstFont());
		lab->setAlignment(Qt::AlignHCenter);

		QLabel* label = new QLabel;

		QMovie *movie = new QMovie(":images/loading.gif");
		label->setMovie(movie);
		label->setAlignment(Qt::AlignHCenter);
		movie->start();

		v_layout->addWidget(lab);
		v_layout->addWidget(label);
		startDialog->setStyleSheet("background: white");
	}
	/**
	 *	\brief Задание титульной строки
	 *	\param newText - новый текст титульной строки
	 */
	void setLabelText(QString newText){lab->setText(newText);}
};
#endif