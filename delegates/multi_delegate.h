#ifndef MULTI_DELEGATE_H
#define	MULTI_DELEGATE_H
#include <winsock2.h>

#include <QtCore>
#include <QtWidgets>
#include "../tmp/modcompar.h"
#include "../logs/logs_model.h"

/**
 *!\class MyComboBox
 *	\brief Комбинированное окно которое, с 3 секундным ожиданием нажатия следующей клавиши, позволяет найти и выбрать значение
 * 
 */
class MyComboBox : public QComboBox
{
public:
	/**
	*	\brief Конструктор класса MyComboBox
	*	\param parent - родительский графический объект
	*/
    MyComboBox(QWidget* parent = 0) : QComboBox(parent), search("")
	{}
protected:
	/**
	*	\brief Обработка нажатия клавишы и ожидания продолжения ввода в течение 3 секунд
	*	\param ev - событие
	*/
    void keyPressEvent (QKeyEvent* ev)
    {
		try
		{
			const QString text = ev->text();
			if (text.isEmpty() || (ev->key() == Qt::Key_Return) || (ev->key() == Qt::Key_Enter))
				QComboBox::keyPressEvent(ev);
			else
			{
				if(time.elapsed() > 3000)
					search.clear();
				search.append(text);
				time.restart();
				int cur_ind = findText(search, Qt::MatchStartsWith);
				setCurrentIndex(cur_ind);
				if(cur_ind == -1)
					search.clear();
			}
		}
		CATCH_EXCEPTION("MyComboBox::keyPressEvent()");
    }
	/**
	*	\brief Сброс введенных клавиш при неактивном состоянии
	*	\param ev - событие изменения активного состояния
	*/
    void focusOutEvent (QFocusEvent* ev)
    {
        search.clear();
        QComboBox::focusOutEvent(ev);
    }
private:
	///Время ожидания
    QTime time;
	///Искомый текст
    QString search;
};


/**
 *!\class HexLineEdit
 *	\brief Реализация редактора целых чисел
 * 
 */
class HexLineEdit : public QLineEdit
{
	Q_OBJECT;
public: 
	/**
	*	\brief Конструктор класса HexLineEdit
	*	\param parent - родительский графический объект
	*/
	HexLineEdit(QWidget* parent = 0) : QLineEdit(parent), minVal(0x0000), maxVal(0xFFFFFFFF), isValid(true)
	{}
	/**
	*	\brief Установление максимального допустимого значения
	*	\param val - максимально допустимое значение
	*/
	void setMaxValue(long long val)
	{
		maxVal = val;
	}
	/**
	*	\brief Установление минимального допустимого значения
	*	\param val - минимально допустимое значение
	*/
	void setMinValue(long long val)
	{
		minVal = val;
	}
	/**
	*	\brief Возврат текущего значения
	*	\return Текущее значение
	*/
	long long getValue()
	{
		return value;
	}
private:
	///Флаг валидности введенных данных
	bool isValid;
	///Текущее значение
	long long value;
	///Максимально допустимое значение
	long long maxVal;
	///Минимально допустимое значение
	long long minVal;
public slots:
	/**
	*	\brief Проверка введенных данных заданному шаблону
	*/
	bool checkText();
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
	/**
	*	\brief Конструктор класса MultiDelegate
	*	\param parent - родительский графический объект
	*/
	MultiDelegate(QObject* parent = 0) : QItemDelegate(parent), paramSingleMode(false), maskMode(false),
										 paramIndex(0), data(std::shared_ptr<QVariantList>(new QVariantList))
	{}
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
	void setParamSingleMode(bool singleMode, int _paramIndex = 0)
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
	void setDefaultData(QAbstractItemModel *model, const QVariantList& values);
	/**
	*	\brief Задание значения элементу модели средства отображения
	*	\param model - модель средства отображения
	*	\param index - индекс в модели средства отображения
	*	\param value - значение
	*	\param dataToModel - отображаемые данные
	*/
	void setData(QAbstractItemModel *model, const QModelIndex& index, QVariant value = "", QVariantList dataToModel = QVariantList());
	/**
	*	\brief Изменение размера внутреннего массива данных 
	*	исходя из количества строк в модели средства отображения
	*	\param row - номер строки в окне ввода матрицы
	*/
	void adjustDataLenght(int row);
	/**
	*	\brief Задание статичной маски ввода для массива
	*	\param mask_list - список масок ввода
	*/
	void setStaticMask(QList<ParamMask*> mask_list);
private:
	/**
	*	\brief Создание строчного редактора с маской ввода и валидацией
	*	\param parent - родительский графический объект
	*	\param input_mask - маска ввода
	*	\param validator - валидатор
	*	\param toolTip - подсказка
	*	\return Строчный редактор с маской ввода и валидацией
	*/
	static QLineEdit* createLineEditEditor(QWidget* parent, QString input_mask, QString validator, QString toolTip);
	///Статичная маска ввода для массива
	QList<ParamMask*> static_mask;
	///Массив редактируемых данных
	std::shared_ptr<QVariantList> data;
	///индекс параметра команды
	int paramIndex;
	///Флаг одиночного режима редактирования
	bool paramSingleMode;
	///Флаг режима работы с маской ввода
	bool maskMode;
	///Вектор указателей параметров
	QList<com_param*>* params;
	///Список масок ввода
	QMap<int, QString> rows_mask_map;//только при работе из параметра матрицы
	///Список зависимостей
	QMap<int, int> rows_dep;//только при работе из главного параметра
signals:
	/**
	*	\brief Сигнал изменения данных
	*	\param model - модель средства отображения
	*	\param index - индекс модели средства отображения
	*/
	void changeData(QAbstractItemModel* model, const QModelIndex& index) const;
	/**
	*	\brief Сигнал необходимости вывода на экран окна для ввода матрицы
	*	\param param - параметр, для которого вводится матрица
	*	\param value - предыдущее значение параметра
	*	\param control_val - управляющее значение
	*/
	void needShowTable(com_param* param, QVariant value, QString control_val) const;
public slots:
	/**
	*	\brief Смена валидатора исходя из маски ввода при изменении данных
	*	\param model - модель средства отображения
	*	\param index - индекс модели средства отображения
	*/
	void setRowMask(QAbstractItemModel* model, const QModelIndex& index);
	/**
	*	\brief Задание внешнего управляющего параметра
	*	\param row - номер строки
	*	\param ctrl_val - управляющий параметр
	*/
	void setControlValueOutSide(int row, QString ctrl_val);
	/**
	*	\brief Задание зависимости строк
	*	\param row - номер строки
	*	\param dep_row - номер строки, от которой существует зависимость
	*/
	void setRowsDependent(int row, int dep_row);
};

#endif