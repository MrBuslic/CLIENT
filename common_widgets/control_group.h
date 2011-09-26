#pragma once

#include <QtCore>
#include <QtGui>

class control_base : public QGroupBox
{
	Q_OBJECT
public:

	control_base(QWidget *parent=0,QString _exe_str="",QString _stop_str="");
	~control_base(){};
protected:
	QPushButton* get_exe_btn() const{return exe_btn;}
	QPushButton* get_add_btn() const{return add_btn;}
	QPushButton* get_del_btn() const{return del_btn;}
	QPushButton* get_clear_btn() const{return clear_btn;}
private:
	QPushButton *exe_btn;
    QPushButton *add_btn;
    QPushButton *del_btn;
	QPushButton *clear_btn;
private:
	QString exe_str;
	QString stop_str;
public slots:
	void changeExeBtnStatus();
};
/**
 * \brief ѕанель управлени€ диалогового режима
 *
 * —одержит кнопки управл€ющими процессом работы с директивами диалогового режима
 */
class control_group : public control_base
{
	Q_OBJECT
public:
	control_group(QWidget *parent=0);
	~control_group(){};
	QPushButton* get_return_btn() const{return return_btn;}
private:
    QPushButton *return_btn;
    QPushButton *save_btn;
    QPushButton *load_btn;
    QLabel *name_lab;
public slots:
	void changeButtonsStatus(bool status);
};

class control_group_auto : public control_base
{
	Q_OBJECT
public:
	control_group_auto(QWidget *parent=0);
	~control_group_auto(){};

private:
	QPushButton *debug_btn;
	QPushButton *check_btn;
    QLabel *name_lab;
public slots:
	void changeButtonsStatus(bool status);
};

