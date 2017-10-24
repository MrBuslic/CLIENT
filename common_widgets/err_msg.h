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
	ErrMsg(QWidget* parent = 0);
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