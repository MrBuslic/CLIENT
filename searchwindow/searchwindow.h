#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtGui>
#include <QtCore>

/**
 *!\class MyLineEdit
 * \brief Поле ввода данных с автоматическим выставление русской раскладки при фокусе мышкой
 */
class MyLineEdit : public QLineEdit
{
  Q_OBJECT

public:
	///Конструктор класса MyLineEdit
	MyLineEdit(QWidget *parent = 0);
	~MyLineEdit();
protected:
	/**
	 *	\brief Переключаение раскладки клавиатуры на русский язык по любому событию мышки
	 *	\param e - событие мышки
	 */
	virtual void mousePressEvent (QMouseEvent * e);
};

/**
 *!\class SearchBox
 * \brief Меню поиска директив
 */
class SearchBox : public QWidget
{
    Q_OBJECT

public:
	///Конструктор класса SearchBox
    SearchBox(QWidget *parent = 0);
	/**
	 *	\brief Загрузка модели элементов списка
	 *	\param processes - список строк
	 */
    void setListData(const QStringList& processes);
protected:
	/**
	 *	\brief Фильтр событий
	 *	\param obj - источник события
	 *	\param ev - событие
	 *	\return Флаг обработки события
	 */
    bool eventFilter(QObject *obj, QEvent *ev);
public slots:
	/*
	*	\brief Подтверждение выбора директивы из меню поиска
	*/
    void doneCompletion();
	/*
	*	\brief Обновление модели элементов списка
	*/
    void renewSearchList();
private:
	/*
	*	\brief Создание меню настройки поиска
	*	\return Меню настройки поиска
	*/
	QMenu* makeMenu();
	///Операция выставления флага поиска с учетом регистра
	QAction* reg_act;
	///Операция выставления флага поиска слова целиком
	QAction* full_act;
	///Операция выставления флага поиска с начала строки
	QAction* start_act;
	///Таймер задержки отображения списка
    QTimer *timer;
	///Модель элементов списка
    QStandardItemModel* search_model;
	///Модель фильтрации элементов списка
    QSortFilterProxyModel* sfp_model;
	///Поле ввода
    MyLineEdit *editor;
	///Список доступных директив
    QListView *popup;
	///Кнопка вызова меню настройки поиска
    QToolButton *option_but;
signals:
	/*
	*	\brief Сигнал подтверждения выбора директивы из меню поиска
	*	\param text - выбранная директива
	*/
    void finishSearch(QString text);
};


#endif
