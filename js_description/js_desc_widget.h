#ifndef JS_DESC_WIDGET_H
#define JS_DESC_WIDGET_H

#include <QtCore>
#include <QtGui>
#include "../common_functions/instruments.h"

class JSDescW: public QGroupBox
{
public:
	JSDescW(QWidget *_parent) : QGroupBox(_parent)
	{
		setMinimumHeight(310);
		setTitle("Описание функции");

		QVBoxLayout* v_layout = new QVBoxLayout(this);
		text_edit = new QTextEdit();
		text_edit->setFont(instruments::firstFont());
		v_layout->addWidget(text_edit);
	};
	QWidget* getTextEdit()
	{
		return static_cast<QWidget*>(text_edit);
	}
private:
	QTextEdit* text_edit;
};


#endif