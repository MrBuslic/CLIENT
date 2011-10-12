#ifndef MULTI_DELEGATE_H
#define	MULTI_DELEGATE_H

#include <QtCore>
#include <QtGui>
#include "../tmp/modcompar.h"

/**
 *!\class HexLineEdit
 *	\brief Реализация редактора целых чисел
 * 
 */
class HexLineEdit : public QLineEdit
{
	Q_OBJECT;
public: 
	///Конструктор класса HexLineEdit
	HexLineEdit(QWidget *parent=0):QLineEdit(parent),minVal(0x0000),maxVal(0xFFFF){
		connect(this,SIGNAL(textEdited(QString)),this,SLOT(checkMinMax(QString)));}
	/**
	*	\brief Установление максимального допустимого значения
	*	\param val - максимально допустимое значение
	*/
	void setMaxValue(int val){maxVal = val;}
	/**
	*	\brief Установление минимального допустимого значения
	*	\param val - минимально допустимое значение
	*/
	void setMinValue(int val){minVal = val;}
	/**
	*	\brief Возврат текущего значения
	*	\return Текущее значение
	*/
	int getValue(){return value;}
private:
	/**
	*	\brief Задание текущего значения по заданным ограничениям
	*/
	void limit()
	{
		if(value<minVal)
			value = minVal;
		if(value>maxVal)
			value = maxVal;
	}
	///Текущее значение
	int value;
	///Максимально допустимое значение
	int maxVal;
	///Минимально допустимое значение
	int minVal;
public slots:
	/**
	*	\brief Проверка введенных данных заданному шаблону
	*/
	void checkMinMax(const QString& text)
	{
		QRegExp rx("^[0][x].*");
		if(rx.exactMatch(text))
		{
			value = text.toInt(0,16);
			limit();	
			setText("0x"+QString::number(value,16).toUpper());
		}
		else
		{
			value = text.toInt();
			limit();
			setText(QString::number(value));
		}
	}
};
/**
 *!\class MultiDelegate
 *	\brief Реализация мультитипового редактора параметров команды
 * 
 *	Список редакторов:
 *	- Комбинированный управляющий элемент
 *	- Строка редактирования
 *	- Окошко счетчика для целых чисел
 *	- Окошко счетчика для дествительных чисел
 *  - Внешнее окно ввода матрицы
 */
class MultiDelegate : public QItemDelegate
{
    Q_OBJECT
 
public:
	///Конструктор класса MultiDelegate
	MultiDelegate(QObject *parent=0):QItemDelegate(parent)
	{
		paramSingleMode = false;
		paramIndex = 0;
		data = new QVariantList();
		rowsInputMask = new QStringList();
		rowsValidator = new QStringList();
	}
	~MultiDelegate(){delete data;}
	///Текущий индекс параметра
	int i;
	/**
	 *	\brief Добавление параметра команды в список редактора
	 *
	 *	По набору данных из параметра выбирается наиболее подходящий редактор.
	 *	Данные текущего выбранного параметра подгружаются в окно редактирования.
	 *	\param _params - список параметров
	 *	
	 */
	void setParam(QList<com_param*>* _params);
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
	*	\brief Возврат массива значений, заданных с помощью редактора
	*	\return массив значений
	*/
	QVariantList returnData() const;
	/**
	*	\brief Задания значений по умолчанию
	*	\param values - массив значений
	*/
	void setDefaultData(QAbstractItemModel *model,const QVariantList& values);
	/**
	*	\brief Задание значения элементу модели средства отображения
	*	\param model - модель средства отображения
	*	\param value - значение
	*	\param index - индекс в модели средства отображения
	*/
	void setData(QAbstractItemModel *model,QVariant value,const QModelIndex& index);
	/**
	*	\brief Изменение размера внутреннего массива данных 
	*	исходя из количества строк в модели средства отображения
	*	\param row - номер строки в окне ввода матрицы
	*/
	void adjustDataLenght(int row);
private:
	///Маска ввода данных матрицы
	QStringList* rowsInputMask;
	///Список текущих применяемых валидаторов Формируется исходя из маски ввода
	QStringList* rowsValidator;
	///Массив редактируемых данных
	QVariantList* data;
	///индекс параметра команды
	int paramIndex;
	///Флаг одиночного режима редактирования
	bool paramSingleMode;
	///Вектор указателей параметров
	QList<com_param*>* params;
signals:
	/**
	*	\brief Сигнал изменения данных
	*	\param model - модель средства отображения
	*	\param index - индекс модели средства отображения
	*/
	void changeData(QAbstractItemModel* model,const QModelIndex& index) const;
	/**
	*	\brief Сигнал необходимости вывода на экран окна для ввода матрицы
	*	\param param - параметр, для которого вводится матрица
	*	\param value - предыдущее значение параметра
	*/
	void needShowTable(com_param* param,QVariant value) const;
public slots:
	/**
	*	\brief Смена валидатора исходя из маски ввода при изменении данных
	*	\param model - модель средства отображения
	*	\param index - индекс модели средства отображения
	*/
	void setRowMask(QAbstractItemModel* model,const QModelIndex& index);
};

#endif