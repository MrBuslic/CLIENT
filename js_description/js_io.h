#ifndef JS_IO_H
#define JS_IO_H

#include <QtCore>

class IO: public QObject
{
	Q_OBJECT
public:
	
	IO(QObject* parent =0){};
	public slots:
		void saveFile(const QString& outDir,const QString& fileName, const QString& content);
		QString readFile(const QString& path);
		void mkPath(QString path);
		QStringList ls(const QString& dir,int recurse,QStringList _allFiles,QString _path);
};


#endif