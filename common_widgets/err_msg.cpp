#include "err_msg.h"

	ErrMsg::ErrMsg(QWidget* parent) : QDialog(parent),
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
