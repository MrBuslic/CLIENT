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
	///Конструктор класса 
	/**
	*	\brief Конструктор класса JSDescW
	*	\param _parent - родительский графический объект
	*/
	JSDescW(QWidget* _parent) : QGroupBox(_parent)
	{
		setMinimumHeight(310);
		setTitle("Описание функции");

		QVBoxLayout* v_layout = new QVBoxLayout(this);
		text_edit = new QTextEdit();
		text_edit->setFont(instruments::mainFont());
		v_layout->addWidget(text_edit);
		QObject::connect(_parent, SIGNAL(changeFuncDesc(QString)), text_edit, SLOT(clear()));
		QObject::connect(_parent, SIGNAL(changeFuncDesc(QString)), text_edit, SLOT(insertHtml(QString)));
	};
	/**
	*	\brief Возвращает указатель на текстовое поле
	*/
	QWidget* getTextEdit()
	{
		return static_cast<QWidget*>(text_edit);
	}
private:
	///Текстовое поле с описанием(в формате html) функции
	QTextEdit* text_edit;
};


#endif