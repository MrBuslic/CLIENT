#ifndef MULTICOMBOBOX_H
#define MULTICOMBOBOX_H

#include <QtGui/QComboBox>
#include <QItemSelectionModel>
/**
 *!\class MultiComboBox
 *	\brief Комбинированный управляющий элемент с возможностью множественного выбора
 */
class MultiComboBox: public QComboBox
{
        Q_OBJECT
public:
	///Конструктор класса MultiComboBox
    MultiComboBox(QWidget* parent=0);
    ~MultiComboBox(){}
	/**
	*	\brief Возврат количества выбранных значений
	*	\return Количество выбранных значений
	*/
	int getSelectedItemsCount();
	/**
	*	\brief Возврат разделителя
	*	\return Разделитель
	*/
	QString getSplitter();
	/**
	*	\brief Задание разделителя 
	*	\param _splitter - разделитель
	*/
	void setSplitter(QString _splitter);
	///Режим выбора
	enum SelectionMode {Single, Multi};
	/**
	*	\brief Установка режима выбора
	*	\param mode - режим выбора
	*/
	void setSelectionMode(SelectionMode mode);
protected:
	/**
	 *	\brief Фильтр событий
	 *	\param obj - источник события
	 *	\param ev - событие
	 *	\return Флаг обработки события
	 */
    bool eventFilter(QObject *obj, QEvent *ev);
	/**
	 *	\brief Скрыть окно со списком доступных значений
	 */
    void hidePopup();
	/**
	 *	\brief Показать окно со списком доступных значений
	 */
    void showPopup();
private:
	  ///Модель выделения элементов списка доступных значений
    QItemSelectionModel* selectModel;
	///Список доступных значений
    QModelIndexList mi_list;
	///Не закрывать окно при следующем событии
    bool skipNextHide;
	///Количество доступных значений
    int defaultItemsCount;
	///Разделитель
    QString splitter;
	/**
	 *	\brief Обновить модель выделения элементов списка
	 */
    void updateSelection();
	/**
	 *	\brief Обновить полученную строку с выбранными элементами
	 */
    void setCurrentText();
};
#endif // MULTICOMBOBOX_H
