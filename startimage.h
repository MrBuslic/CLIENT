#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>
#include "../common_functions/instruments.h"

class MyLoadImage
{
private:
	QDialog*  startDialog;
	QLabel* lab;
public:
	QWidget* getDialog()
	{
		return static_cast<QWidget*>(startDialog);
	}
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
		startDialog->setWindowOpacity(0.5);
		startDialog->setStyleSheet("background: white");
	}
	void setLabelText(QString newText){lab->setText(newText);}
};
#endif