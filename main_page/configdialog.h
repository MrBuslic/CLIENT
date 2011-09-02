#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include "confdlg_ui.h"
#include "../logs/logs_model.h"

/**
 *	\brief Главное окно приложения
 *
 *	Главное окно содержит список режимов и предоставляет возможность их(режимов) смены.
 */
class ConfigDialog : public QWidget
{
    Q_OBJECT

public:
    ConfigDialog(QWidget* parent = 0);
	~ConfigDialog();
	confdlg_ui ui;
signals:
	void pageChanged(QString);
	void retBtnStatus(bool status);
public slots:
	void toPage(QString pageName);
	 /**
	 *	\brief Тестирование МКПА после запуска
	 *
	 */
	void initTest();
	/**
	 *	\brief Обработка переключения режима
	 *	
	 *	При нажатии на пиктограммы режимов происходит их переключение. #changePage обрабатывает нажатие на пиктограмму и обеспечивает корректное переключение режима.
	 *	\param current - устанавливаемая страница режима
	 *	\param previous - предыдущая страница режима
	 */
	void changePage(QListWidgetItem *current, QListWidgetItem *previous);
};



#endif
