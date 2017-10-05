#ifndef ERR_MSG_H
#define ERR_MSG_H


#include <qdialog.h>
#include <qlayout.h>
#include <qcheckbox.h>
#include <qpushbutton.h>
#include <qlabel.h>

class ErrMsg : public QDialog
{
	Q_OBJECT
public:
	ErrMsg(QWidget* parent = 0) : QDialog(parent),
		check("Не показывать это уведомление в дальнейшем"),
		acceptButton("Да")
	{
		QVBoxLayout* v_layout = new QVBoxLayout(this);
		label.setAlignment(Qt::AlignHCenter);
		v_layout->addWidget(&label);
		v_layout->addWidget(&acceptButton,0, Qt::AlignRight);
		v_layout->addWidget(&check);

		connect(&acceptButton, SIGNAL(clicked()), this, SLOT(accept()));
		connect(&check, SIGNAL(stateChanged(int)), this, SIGNAL(changeCheckState(int)));
	}
	void setText(const QString& text)
	{
		label.setText(text);
	}
	bool getCheckState() const
	{
		return check.isChecked();
	}
private:
	QCheckBox check;
	QPushButton acceptButton;
	QLabel label;
signals:
	void changeCheckState(int state);
};

#endif//ERR_MSG_H