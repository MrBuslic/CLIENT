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
public:
	control_group(QWidget *_parent);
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
};
