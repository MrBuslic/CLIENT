#ifndef DELEGATES_H
#define	DELEGATES_H
#include <QtCore>
#include <QtWidgets>
/**
 *!\class TimeEditDelegate
 *	\brief Реализация редактора времени
 * 
 */
class TimeEditDelegate : public QItemDelegate
{
    Q_OBJECT

public:
	/**
	*	\brief Конструктор класса TimeEditDelegate
	*	\param parent - родительский графический объект
	*/
    TimeEditDelegate(QObject *parent = 0);
	/**
	*	\brief Функция создания редактора
	*	\param parent - указатель на родителя компонента
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Редактор
	*/
    QWidget *createEditor(QWidget* parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const;
	/**
	*	\brief Функция задания исходных данных редактору
	*	\param editor - указатель редактор
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setEditorData(QWidget* editor, const QModelIndex &index) const;
	/**
	*	\brief Функция передачи данных в модель
	*	\param editor - указатель на редактор
	*	\param model - указатель на модель данных
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex &index) const;
	/**
	*	\brief Функция стилевого отображения
	*	\param editor - указатель на редактор
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void updateEditorGeometry(QWidget* editor,
        const QStyleOptionViewItem &option, const QModelIndex &index) const;
signals:
	/**
	*	\brief Сигнал изменения данных
	*	\param row - номер строки в графическом объекте
	*/
	void changeData(int row) const;
};

#endif