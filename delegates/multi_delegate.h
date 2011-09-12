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

class HexLineEdit : public QLineEdit
{
	Q_OBJECT;
public: 
	HexLineEdit(QWidget *parent=0):QLineEdit(parent)
	{
		QRegExp rx("[A-Fa-f0-9x]");
		QRegExpValidator v(rx, 0);
		setValidator(&v);
		connect(this,SIGNAL(textChanged(QString)),this,SLOT(checkMinMax(QString)));
	}
	void setMaxValue(int val){maxVal = val;}
	void setMinValue(int val){minVal = val;}
	int getValue(){return value;}
private:
	void limit()
	{
		if(value<minVal)
			value = minVal;
		if(value>maxVal)
			value = maxVal;
	}
	int value;
	int maxVal;
	int minVal;
public slots:
	void checkMinMax(const QString& text)
	{
		if(text.contains(QRegExp("^0x*")))
		{
			value = text.toInt(0,16);
			limit();
			QString str = "0x";
			if(value<16)
				str+="0";
			setText(str+QString::number(value,16).toUpper());
		}
		else
		{
			value = text.toInt();
			limit();
			setText(QString::number(value));
		}
	}
};

class MultiDelegate : public QItemDelegate
{
    Q_OBJECT
 
public:
	MultiDelegate(QObject *parent=0):QItemDelegate(parent)
	{
		paramSingleMode = false;
		paramIndex = 0;
		data = new QVariantList();
	}
	~MultiDelegate()
	{
		delete data;
	}
	int i;
	/**
	 *	\brief Добавление параметра команды в список редактора
	 * 
	 *	По набору данных из параметра выбирается наиболее подходящий редактор.
	 *	Данные текущего выбранного параметра подгружаются в редактор.
	 *	
	 */
	void setParam(QList<com_param*>* _param);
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
	/**
	*	\brief Установка режима редактирования одиночного типа данных
	*	Все значения колонки таблицы собираются в одно
	*	\param singleMode - флаг установки режима
	*	\param _paramIndex - индекс параметра команды, подлежищего редактированию в одиночном режиме
	*/
	void setParamSingleMode(bool singleMode,int _paramIndex=0)
	{
		paramSingleMode = singleMode;
		paramIndex = _paramIndex;
	}
	/**
	*	\brief Возвращает массив значений, заданных с помощью редактора
	*	\return массив значений
	*/
	QVariantList returnData() const;
	/**
	*	\brief Функция задания значений по умолчанию
	*	\param values - массив значений
	*/
	void setDefaultData(const QVariantList& values) const;
	void setData(QVariant value,const QModelIndex& index);
	void addEmptyValueToData(){data->push_back(QVariant());}
	void removeDataValue(int i){data->removeAt(i);}
private:
	///Массив редактируемых данных
	QVariantList* data;
	///индекс параметра команды
	int paramIndex;
	///Флаг одиночного режима редактирования
	bool paramSingleMode;
	///Вектор указателей параметров
	QList<com_param*>* params;
signals:
	void changeData() const;
	void blocked(bool block) const;
	void needShowTable(com_param* param,QVariant value) const;
};

#endif