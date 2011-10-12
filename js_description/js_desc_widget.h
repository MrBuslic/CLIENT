#ifndef JS_DESC_WIDGET_H
#define JS_DESC_WIDGET_H

#include <QtCore>
#include <QtGui>
#include "../common_functions/instruments.h"
/**
 *!\class JSDescW
 * \brief Реализация интерфейса отображения описания функций на странице редактора
 *	
  *	
 */
class JSDescW: public QGroupBox
{
public:
	///Конструктор класса JSDescW
	JSDescW(QWidget *_parent) : QGroupBox(_parent)
	{
		setMinimumHeight(310);
		setTitle("Описание функции");

		QVBoxLayout* v_layout = new QVBoxLayout(this);
		text_edit = new QTextEdit();
		text_edit->setFont(instruments::firstFont());
		v_layout->addWidget(text_edit);
	};
	/**
	*	\brief Возвращает указатель на текстовое поле
	*/
	QWidget* getTextEdit(){return static_cast<QWidget*>(text_edit);}
private:
	///Текстовое поле с описанием(в формате html) функции
	QTextEdit* text_edit;
};


#endif