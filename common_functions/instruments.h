#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>

namespace instruments{
	/**
	*	\brief Функция перевода массива в строку
	*	\param list - массив данных
	*/
	QString variantListToString(const QVariantList& list);
	QVariantList MapToList(const QVariantMap& m_map);
	bool checkFile(const QString& fileName,QStringList& errors);
	void evaluateFile(QScriptEngine* _engine,const QString& fileName);
	void make_JSDescription();
	QFont firstFont();
}


#endif