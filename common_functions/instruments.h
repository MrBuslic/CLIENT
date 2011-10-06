#ifndef INSTRUMENTS_H
#define INSTRUMENTS_H

#include <QScriptEngine>
#include <QStandardItem>
#include <QTreeWidgetItem>
namespace instruments{
	/**
	*	\brief Функция перевода массива в строку
	*	\param list - массив данных
	*/
	QString variantListToString(const QVariantList& list);
	QVariantList MapToList(const QVariantMap& m_map);
	bool checkFile(const QString& fileName,QStringList& errors);
	void make_JSDescription();
	QFont firstFont();
	QStandardItem* findTreeItem(QStandardItem* item,const QString& processName);
	void makeProtocolMessage(QString log_str, QVariant res);
	QString autoPN();
	QString dialPN();
	QString editPN();
	QString archPN();
	QString protocolsPath();
	QString commandToStr(QString name, QVariantList values);
	void makeConnectsToServer(QObject* signal_obj,QObject* slot_obj);
	void changeModeMsg(const QString& text);
	QString readFile(const QString& fileName);
	QStringList splitFile(const QString& fileName);
	QVariant exe_com(const QString& name, const QString& head, const QVariantList& values,QString& log_str);
	bool checkCommandParams(const QVariantList& params);
	bool makeParamInputCriticalMsg(const QVariantList& params);
	void setKeyBoardLanguage(QString lng);
	void setFilterItemIcon(QTreeWidgetItem* item,bool state);
	bool showSimpleMsg(QString title,QString text);
	bool showAdvanceMsg(bool tested, bool& noNotification,QString text);
	QString deleteExeScriptCode(QString program,int line,QString funcName);
}

#endif