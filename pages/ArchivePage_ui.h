#pragma once

#include <QtCore>
#include <QtGui>
class ArchivePage_ui
{
public:
	ArchivePage_ui(QWidget* host);
	~ArchivePage_ui();
	void setUpDialog();
private:
	///Главное окно
	QWidget* host_widget;
};