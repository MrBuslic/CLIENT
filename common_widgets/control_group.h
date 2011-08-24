#pragma once

#include <QtCore>
#include <QtGui>

/**
 * \brief ѕанель управлени€ диалогового режима
 *
 * —одержит кнопки управл€ющими процессом работы с директивами диалогового режима
 */
class control_group : public QGroupBox
{
	Q_OBJECT
public:
	control_group(QWidget *parent);
	~control_group();

private:
    QPushButton *exec_btn;
    QPushButton *return_btn;
    QPushButton *show_hide_btn;
    QPushButton *add_btn;
    QPushButton *clear_btn;
    QPushButton *save_btn;
    QPushButton *del_btn;
    QPushButton *load_btn;
    QLabel *name_lab;
public:
	QPushButton* get_exe_btn() const
	{
		return exec_btn;
	}
	QPushButton* get_add_btn() const
	{
		return add_btn;
	}
	QPushButton* get_clear_btn() const
	{
		return clear_btn;
	}
	QPushButton* get_del_btn() const
	{
		return del_btn;
	}
	QPushButton* get_save_btn() const
	{
		return save_btn;
	}
	QPushButton* get_load_btn() const
	{
		return load_btn;
	}
	QPushButton* get_return_btn() const
	{
		return return_btn;
	}
public slots:
	void changeButtonsStatus(bool status);
};

class control_group_auto : public QGroupBox
{
	Q_OBJECT
public:
	control_group_auto(QWidget *parent);
	~control_group_auto();

private:
    QPushButton *exec_btn;
    QPushButton *add_btn;
	QPushButton *debug_btn;
    QPushButton *clear_btn;
	QPushButton *check_btn;
    QLabel *name_lab;
public:
	QPushButton* get_exe_btn() const
	{
		return exec_btn;
	}
	QPushButton* get_add_btn() const
	{
		return add_btn;
	}
	QPushButton* get_debug_btn() const
	{
		return debug_btn;
	}
	QPushButton* get_clear_btn() const
	{
		return clear_btn;
	}
	QPushButton* get_check_btn() const
	{
		return check_btn;
	}
public slots:
	void setButtonsStatus(bool status);
};

