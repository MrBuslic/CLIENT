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
	//virtual void mousePressEvent (QMouseEvent * e);
};
enum FR_Flags {FR_REGEXP = 1, FR_MATCHCASE = 2, FR_WHOLEWORD = 4, FR_FROMSTART = 8};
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
private slots:
	void agreeWithOutList();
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

class FindReplaceWidget : public QDialog
{
    Q_OBJECT

public:
    FindReplaceWidget(QWidget *parent = 0);
	QString getSearchText();
	QString getReplaceText() {return replaceLineEdit->text();}
	QPushButton* getSearchBtn() const{return searchButton;}
	QPushButton* getReplaceBtn() const{return replaceButton;}
	QPushButton* getReplaceAllBtn() const{return replaceAllButton;}
	int getFlags(){return flags;}
private:
	int flags;
    QLabel *searchLabel;
    QLineEdit *searchLineEdit;
    QLabel *replaceLabel;
    QLineEdit *replaceLineEdit;
    //QCheckBox *caseCheckBox; //Здесь может быть Ваш комментарий
    QCheckBox *regExpCheckBox;
    QCheckBox *wholeWordsCheckBox;
    QCheckBox *fromStartCheckBox;
    QDialogButtonBox *buttonBox;
    QPushButton *searchButton;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;
    QPushButton *moreButton;
    QWidget *extension;
	void updateFlags();
public slots:
    void changeMoreButtonText(bool toggled){moreButton->setText((toggled) ? "-" : "+");}
};
#endif
