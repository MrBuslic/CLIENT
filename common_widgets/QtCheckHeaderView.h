#ifndef QTCHECKHEADERVIEW_H
#define QTCHECKHEADERVIEW_H
#include <QtGui/QHeaderView>

#include <QtCore/QList>
#include <QtCore/QMap>
#include "../logs/logs_model.h"
class QAbstractItemModel;
/**
 *!\class QtCheckHeaderView
 *	\brief Заголовок таблицы с флаговыми кнопками
 *	Создает для заданных строк(при горизонтальной ориентации)/столбцов(при вертикальной ориентации) режим с флагами, 
 *	т.е. флаговую кнопку(флаги) на каждую ячейку строки/столбца.
 *	Состояние главного флага в заголовке строки/столбца зависит от флагов в ячейках таблицы.
 *  При нажатии на главный флаг в заголовке строки/столбца все флаги строк/столбцов меняют состояния.
 */
class QtCheckHeaderView: public QHeaderView
{
    Q_OBJECT

    public:
		/**
		 *	\brief Конструктор класса QtCheckHeaderView
		 *	\param orientation - ориентация флагов(горизонтальная, вертикальная)
		 *	\param parent - родительский графический объект
		 */
        QtCheckHeaderView(Qt::Orientation orientation, QWidget *parent = 0);
		/**
		 *	\brief Возвращает список индексов строк(при горизонтальной)/столбцов(при вертикальной) с режимом с флагами
		 *	\return Список индексов
		 */
        QList<int> checkableIndexes() const
        {
            return mCheckableIndexes;
        }
		/**
		 *	\brief Включение для строки(при горизонтальной)/стоблца(при вертикальной) режим с флагами
		 *	\param logicalIndex - индекс строки/стоблца
		 *	\return Успешность выставления режима
		 */
        bool addCheckable(int logicalIndex)
        {
			try
			{
				if (model() && !mCheckableIndexes.contains(logicalIndex))
				{
					mCheckableIndexes.append(logicalIndex);
					mCheckStates.insert(logicalIndex, Qt::Unchecked);
					updateCheckbox(logicalIndex);
					return true;
				}
			}
			CATCH_EXCEPTION("QtCheckHeaderView::addCheckable()");
            return false;
        }
		/**
		 *	\brief Выключение для строки(при горизонтальной)/стоблца(при вертикальной) режим с флагами
		 *	\param logicalIndex - индекс строки/стоблца
		 */
        void removeCheckable(int logicalIndex)
        {
            mCheckableIndexes.removeOne(logicalIndex);
            mCheckStates.remove(logicalIndex);
        }
		/**
		 *	\brief Задание модели элементов
		 *	\param model - модель элементов
		 */
        void setModel(QAbstractItemModel* model);
		/**
		 *	\brief Обновление главного флага заголовка строки(при горизонтальной)/стоблца(при вертикальной)
		 *	\param logicalIndex - индекс строки/стоблца
		 */
		void updateCheckbox(int logicalIndex);
		/**
		 *	\brief Обновление флага ячейки таблицы
		 *	\param index - индекс элемента модели таблицы
		 *	\param checked - состояние флага
		 */
		void updateIndexCheckBox(const QModelIndex& index, Qt::CheckState checked);
    protected slots:
		/**
		 *	\brief Изменение данных таблицы
		 *	\param topLeft - верхний левый индекс таблицы
		 *	\param bottomRight - нижний правый индекс таблицы
		 */
        virtual void dataChanged(const QModelIndex & topLeft, const QModelIndex & bottomRight);
    protected:
		/**
		 *	\brief Обарботчик событий нажатия клавиш мыши
		 *	\param ev - событие нажатия клавиши мыши
		 */
        void mousePressEvent(QMouseEvent* ev);
		/**
		 *	\brief Отрисовка области
		 *	\param painter - отрисовщик
		 *	\param rect - область отрисовки
		 *	\param logicalIndex - индекс строки/стоблца
		 */
        void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const;
		///Список индексов строк(при горизонтальной)/столбцов(при вертикальной) с режимом флагов
        QList<int> mCheckableIndexes;
		///Список состояний
        QMap<int, Qt::CheckState> mCheckStates;
		///Флаг изменения блокировки
        bool blockDataChanged;
		///Список областей отрисовки
        mutable QMap<int, QRect> mSectionRects;
		/**
		 *	\brief Обновление модели элементов строки/стоблца
		 *	\param logicalIndex - индекс строки/стоблца
		 */
        void updateModel(int logicalIndex);
		/**
		 *	\brief Задает область отрисовки
		 *	\param option - стилевые настройки
		 *	\param bounding - область ограничения
		 *	\return Область отрисовки
		 */
        QRect checkRect(const QStyleOptionHeader& option, const QRect& bounding) const;
		/**
		 *	\brief Возвращает результат проверки на наличие выбранных элементов в строке
		 *	\param row - номер строки
		 *	\return Истину, если есть элементы, выбранные в строке.
		 */
        inline bool rowIntersectsSelection(int row) const
        {
			try
			{
				return (selectionModel() ? selectionModel()->rowIntersectsSelection(row, rootIndex()) : false);
			}
			CATCH_EXCEPTION("QtCheckHeaderView::rowIntersectsSelection()");
			return false;
        }
		/**
		 *	\brief Возвращает результат проверки на наличие выбранных элементов в столбце
		 *	\param column - номер строки
		 *	\return Истину, если есть элементы, выбранные в столбце.
		 */
        inline bool columnIntersectsSelection(int column) const
        {
			try
			{
				return (selectionModel() ? selectionModel()->columnIntersectsSelection(column, rootIndex()) : false);
			}
			CATCH_EXCEPTION("QtCheckHeaderView::columnIntersectsSelection()");
			return false;
        }
		/**
		 *	\brief Возвращает результат проверки на наличие выбранных элементов 
		 *	в зависимости от ориентации таблицы
		 *	\param logical - номер строки/столбца
		 *	\return Истину, если есть элементы, выбранные в строке/столбце.
		 */
        inline bool sectionIntersectsSelection(int logical) const
        {
			try
			{
				return (orientation() == Qt::Horizontal ? columnIntersectsSelection(logical) : rowIntersectsSelection(logical));
			}
			CATCH_EXCEPTION("QtCheckHeaderView::sectionIntersectsSelection()");
			return false;
        }
		/**
		 *	\brief Возвращает результат проверки на наличие выделенных элементов в строке
		 *	в зависимости от ориентации таблицы
		 *	\param row - номер строки
		 *	\return Истину, если есть элементы, выделенные в строке.
		 */
        inline bool isRowSelected(int row) const
        {
			try
			{
				return (selectionModel() ? selectionModel()->isRowSelected(row, rootIndex()) : false);
			}
			CATCH_EXCEPTION("QtCheckHeaderView::isRowSelected()");
			return false;
        }
		/**
		 *	\brief Возвращает результат проверки на наличие выделенных элементов в столбце
		 *	в зависимости от ориентации таблицы
		 *	\param column - номер столбца
		 *	\return Истину, если есть элементы, выделенные в столбце.
		 */
        inline bool isColumnSelected(int column) const
        {
			try
			{
				return (selectionModel() ? selectionModel()->isColumnSelected(column, rootIndex()) : false);
			}
			CATCH_EXCEPTION("QtCheckHeaderView::isColumnSelected()");
			return false;
        }
};

#endif //#ifndef QTCHECKHEADERVIEW_H
