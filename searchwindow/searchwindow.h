#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtGui>
#include <QtCore>
#include <Windows.h>
#include <QToolButton>
#include <QDialog>
#include <QLineEdit>
#include <QWidget>
#include <QMenu>
#include <QListView>
#include <QPushButton>
#include <QCheckBox>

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
	~SearchBox();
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
	/*
	*	\brief Подтверждение выбора при нажатии клавишы Enter в поле ввода
	*	При отсутствии вариантов очищает поле вводаи скрывает список.
	*	При наличие одниночного варианта- выбрает его.
	*	При наличии от 2-х и более вариантов выводит список
	*/
	void agreeWithOutList();
	/*
	*	\brief Фокус на поле поиска директивы
	*/
	void SetFocusToSearch();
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
    QLineEdit *editor;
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
	/*
	*	\brief Фокус на поле поиска директивы
	*/
	void FocusToSearch();
};

/**
*	Настройки поиска и замены в тексте:
*	FR_REGEXP - поиск по регулярному выражению
*	FR_MATCHCASE - искать с учетом регистра
*	FR_WHOLEWORD - искать слово целиком
*	FR_FROMSTART - поиск с начала
*	FR_FORWARD - направление поиска
*/
enum FR_Flags {FR_REGEXP = 1, FR_MCASE = 2, FR_WW = 4, FR_FROMSTART = 8, FR_FORWARD = 16};

/**
 *!\class FindReplaceWidget
 * \brief Меню поиска и замены в тексте
 */
class FindReplaceWidget : public QDialog
{
    Q_OBJECT

public:
	/**
	*	\brief Конструктор класса SearchBox
	*	\param parent - родительский графический объект
	*/
    FindReplaceWidget(QWidget* parent = 0);
	/**
	 * \brief Выдает искомый текст
	 * \return Искомый текст
	 */
	QString getSearchText();
	 /**
	 * \brief Выдает указатель на поиска
	 * \return Указатель на поиска
	 */
	QLineEdit* getFindField()
	{
		return searchLineEdit;
	}
	/**
	 * \brief Выдает текст замены
	 * \return Текст замены
	 */
	QString getReplaceText()
	{
		return replaceLineEdit->text();
	}
	/**
	 * \brief Выдает указатель на кнопку поиска
	 * \return Указатель на кнопку поиска
	 */
	QPushButton* getSearchBtn() const
	{
		return searchButton;
	}
	/**
	 * \brief Выдает указатель на кнопку замены
	 * \return Указатель на кнопку замены
	 */
	QPushButton* getReplaceBtn() const
	{
		return replaceButton;
	}
	/**
	 * \brief Выдает указатель на кнопку "заменить все"
	 * \return Указатель на кнопку "заменить все"
	 */
	QPushButton* getReplaceAllBtn() const
	{
		return replaceAllButton;
	}
	/**
	 * \brief Выдает текущие установленные флаги
	 * \return Битовыми флаги
	 */
	int getFlags()
	{
		return flags;
	}
private:
	///Битовыми флаги
	int flags;
	///Поле ввода искомого текста
    QLineEdit *searchLineEdit;
	///Поле ввода текста замены
    QLineEdit *replaceLineEdit;
	///Флаг поиска регулярного выражения
    QCheckBox *regExpCheckBox;
	///Флаг поиска слова целиком
    QCheckBox *wholeWordsCheckBox;
	///Флаг поиска слова целиком
    QCheckBox *fromStartCheckBox;
	///Флаг направления поиска
	QCheckBox *forwardCheckBox;
	///Кнопка поиска
    QPushButton *searchButton;
	///Кнопка одиночной замены
    QPushButton *replaceButton;
	///Кнопка "заменить все"
    QPushButton *replaceAllButton;
	///Кнопка расширения настроек поиска
	QPushButton* moreButton;
public slots:
	/**
	 * \brief Изменение текста кнопки расширения настроек поиска
	 * \param toggled - флаг раскрытия меню дополнительных настроек
	 */
    void changeMoreButtonText(bool toggled)
	{
		moreButton->setText((toggled) ? "-" : "+");
	}
	/**
	 * \brief Обновление флагов
	 */
	void updateFlags();
signals:
	void flagsChanged(int flags);
};
#endif
