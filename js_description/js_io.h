#ifndef JS_IO_H
#define JS_IO_H

#include <QtCore>

/**
 *	\brief Механизм ввода-вывода (работа с файлами) для генератора описаний функций
 *	
 */
class IO: public QObject
{
	Q_OBJECT
public:
	/**
	*	\brief Конструктор класса IO
	*	\param parent - родительский графический объект
	*/
	IO(QObject* parent = 0) : QObject(parent)
	{}
public slots:
	/**
	 *	\brief Сохранение собранной информации в файл
	 *	\param outDir - выходной путь
	 *	\param fileName - имя выходного файла
 	 *	\param content - данные
	*/
	void saveFile(const QString& outDir, const QString& fileName, const QString& content);
	/**
	 *	\brief Чтение файла с данными
	 *	\param path - путь к файлу
 	 *	\return содержимое файла
	*/
	QString readFile(const QString& path);
	/**
	 *	\brief Создание заданного пути
	 *	\param path - путь
	*/
	void mkPath(QString path);
	/**
	 *	\brief Чтение исходных файлов
	 *	\param path - путь к исходным файлам
	 *	\param recurse - максимально допустимый уровень рекурсии
	 *	\param _allFiles - текущий список файлов (используется для рекурсии)
	 *	\param _path - текущий путь к файлам (не используется, добавлен чтоб не ломать механику скриптов сборщика)
	 *	Если не задан путь к файлу он равен пути к исходным файлам
	 *
 	 *	\return Список всех найденных файлов
	*/
	QStringList ls(const QString& dir, int recurse, QStringList _allFiles, QString _path);
};


#endif