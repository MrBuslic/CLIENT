#ifndef HTML_DELEGATE_H
#define HTML_DELEGATE_H

#include <QStyledItemDelegate>
#include <QTextDocument>
#include <QPainter>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include "../common_functions/instruments.h"

/**
 *!\class HtmlDelegate
 *	\brief Элемент отображения html тегов в таблице
 *	
 */
class HtmlDelegate : public QStyledItemDelegate
{
protected:
	/**
	*	\brief Функция стилевого изображения текста
	*	\param painter - рисовальщик
	*	\param option - стилевые настройки отображения
	*	\param index - индекс модели данных
	*/
    void paint ( QPainter * painter, const QStyleOptionViewItem & option, const QModelIndex & index ) const
	{
		QStyleOptionViewItemV4 optionV4 = option;
		initStyleOption(&optionV4, index);

		QStyle *style = optionV4.widget ? optionV4.widget->style() : QApplication::style();

		QTextDocument doc;
		doc.setHtml(optionV4.text);
		doc.setDefaultFont(instruments::firstFont());

		/// Painting item without text
		optionV4.text = QString();
		style->drawControl(QStyle::CE_ItemViewItem, &optionV4, painter);

		QAbstractTextDocumentLayout::PaintContext ctx;

		// Highlighting text if item is selected
		if (optionV4.state & QStyle::State_Selected)
			ctx.palette.setColor(QPalette::Text, optionV4.palette.color(QPalette::Inactive, QPalette::HighlightedText));

		QRect textRect = style->subElementRect(QStyle::SE_ItemViewItemText, &optionV4);
		painter->save();
		painter->translate(textRect.topLeft());
		painter->setClipRect(textRect.translated(-textRect.topLeft()));
		doc.documentLayout()->draw(painter, ctx);
		painter->restore();
	}
	/**
	*	\brief Задание области применения стилей
	*	\param option - стилевые настройки отображения
	*	\param index - индекс модели данных
	*	\return Размер области
	*/
	QSize sizeHint ( const QStyleOptionViewItem & option, const QModelIndex & index ) const
	{
		QStyleOptionViewItemV4 optionV4 = option;
		initStyleOption(&optionV4, index);

		QTextDocument doc;
		doc.setHtml(optionV4.text);
		doc.setDefaultFont(instruments::firstFont());

		return 	QSize(doc.size().width(), doc.size().height());
	}
};

#endif