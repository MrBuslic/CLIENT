#ifndef STARTIMAGE_H
#define STARTIMAGE_H
#include <QtGui>
#include <QtCore>
#include "common_functions/instruments.h"
#include "additional_thread/execThread.h"
#include <phonon\audiooutput.h>
#include <phonon\mediaobject.h>
#include "QProgressIndicator.h"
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
	MyLoadImage():QDialog(), music_file_path(QCoreApplication::applicationDirPath() + "/loading.mp3")
	{		
		QVBoxLayout * v_layout = new QVBoxLayout(this);

		lab = new QLabel(" Подключение к первому серверу...");
		lab->setFont(instruments::firstFont());
		lab->setAlignment(Qt::AlignHCenter);
		lab->setGraphicsEffect(instruments::getTextShadowEffect());

		QLabel* label = new QLabel;

		QMovie *movie = new QMovie(":images/loading.gif");
		label->setMovie(movie);
		label->setAlignment(Qt::AlignHCenter);
		movie->start();

		v_layout->addWidget(lab);
		v_layout->addWidget(label);
		v_layout->setMargin(0);
		setWindowFlags(Qt::FramelessWindowHint);
		setAttribute(Qt::WA_TranslucentBackground);
		mediaObject = new Phonon::MediaObject();
		mediaObject->setTickInterval(10);
		mediaObject->setCurrentSource(Phonon::MediaSource(music_file_path));
		Phonon::AudioOutput *audioOutput = new Phonon::AudioOutput(Phonon::MusicCategory);
		Phonon::Path path = Phonon::createPath(mediaObject, audioOutput);
		connect(mediaObject, SIGNAL(aboutToFinish()), this, SLOT(repeatMusic()));
		mediaObject->play();
	}
	void stopSound()
	{
		disconnect(mediaObject, SIGNAL(aboutToFinish()), this, SLOT(repeatMusic()));
		mediaObject->stop();
	}
private:
	///Титульная строка главного диалогового окна
	QLabel* lab;
	QString music_file_path;
	Phonon::MediaObject *mediaObject;
public slots:
	void repeatMusic()
	{
		mediaObject->enqueue(music_file_path);
	}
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