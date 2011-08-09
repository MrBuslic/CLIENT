#ifndef JS_DESC_WIDGET_H
#define JS_DESC_WIDGET_H

#include <QtCore>
#include <QtGui>

class JSDescW: public QGroupBox
{
public:
	JSDescW(QWidget *_parent) : QGroupBox(_parent)
	{
		QFont font;
		font.setPointSize(11);
		font.setBold(true);
		font.setFamily(QString::fromUtf8("Arial"));
		
		setMinimumHeight(310);
		setTitle("Описание функции");

		QVBoxLayout* v_layout = new QVBoxLayout(this);
		text_edit = new QTextEdit();
		text_edit->setFont(font);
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