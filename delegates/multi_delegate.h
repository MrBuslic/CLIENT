#ifndef MULTI_DELEGATE_H
#define	MULTI_DELEGATE_H
#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"
	/**
	 *	\brief Реализация множественного редактора параметров команды
	 * 
	 *	Список редакторов:
	 *	- Комбинированный управляющий элемент
	 *	- Строка редактирования
	 *	- Окошко счетчика для целых чисел
	 *	- Окошко счетчика для цдествительных чисел
	 */
class MultiDelegate : public QItemDelegate
{
    Q_OBJECT
 
public:
	MultiDelegate(QObject *parent=0):QItemDelegate(parent){}
	~MultiDelegate()
	{
		for (int i=0; i<params.count(); i++)
			delete params[i];

	}
	/**
	 *	\brief Добавление параметра команды в список редактора
	 * 
	 *	По набору данных из параметра выбирается наиболее подходящий редактор.
	 *	Данные текущего выбранного параметра подгружаются в редактор.
	 *	
	 */
	void setParam(com_param* param);

	/**
	*	\brief Очистка списка параметров
	*
	*/
	void clearParams();
	/**
	*	\brief Функция создания редактора
	*	\param parent - указатель на родителя компонента
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*	\return Редактор
	*/
	QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const;
	/**
	*	\brief Функция задания исходных данных редактору
	*	\param editor - указатель редактор
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setEditorData(QWidget *editor, const QModelIndex &index) const;
	/**
	*	\brief Функция передачи данных в модель
	*	\param editor - указатель на редактор
	*	\param model - указатель на модель данных
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const;
	/**
	*	\brief Функция стилевого отображения
	*	\param editor - указатель на редактор
	*	\param option - стилевые опции отображения
	*	\param index - ссылка на индекс в модели средства отображения
	*/
    void updateEditorGeometry(QWidget *editor,
        const QStyleOptionViewItem &option, const QModelIndex &index) const;
private:
	///Вектор указателей параметров
	QVector<com_param*> params;
};

#endif