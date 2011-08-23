#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>
#include <QStandardItem>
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
	QStandardItem* findTreeItem(QStandardItem* item,const QString& processName);
	QString makeProtocolMessage(QString name, QVariantList values, QVariant res);
	QString autoPN();
	QString dialPN();
	QString editPN();
	void makeConnectsToServer(QObject* signal_obj,QObject* slot_obj);
	void changeModeMsg(const QString& text);
}

#endif