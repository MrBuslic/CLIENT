#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>

class MyLoadImage
{
private:
	QDialog*  startDialog;
public:
	QWidget* getDialog()
	{
		return static_cast<QWidget*>(startDialog);
	}
	MyLoadImage()
	{
		startDialog = new QDialog(0,Qt::SplashScreen);
		startDialog->setFixedSize(220,250);
			
		QVBoxLayout * v_layout = new QVBoxLayout(startDialog);
		
		QFont font;
		font.setPointSize(15);
		font.setBold(true);
		font.setFamily(QString::fromUtf8("Arial"));

		QLabel* lab = new QLabel(" Поиск сервера...");
		lab->setFont(font);
		lab->setFixedWidth(220);


		QLabel* label = new QLabel;

		QMovie *movie = new QMovie("images/loading.gif");
		label->setMovie(movie);
		movie->start();

		v_layout->addWidget(lab);
		v_layout->addWidget(label);
		startDialog->setWindowOpacity(0.5);
		startDialog->setStyleSheet("background: white");
	}	
};
#endif