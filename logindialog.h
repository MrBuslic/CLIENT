#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QtGui>
#include "../common_functions/instruments.h"

class LoginDialog : public QDialog
{
    Q_OBJECT
private:
    QLabel* labelUsername;
    QLabel* labelPassword;
	QLabel* labelError;
    QLineEdit* editUsername;
    QLineEdit* editPassword;
    QDialogButtonBox* buttons;
	QCheckBox* chbox;
	QSettings login_settings;
public:
	LoginDialog(QWidget *parent = 0) : QDialog(parent),
		login_settings("HKEY_LOCAL_MACHINE\\SOFTWARE\\Cometa\\СПО МКПА для БКУПИ\\archive", QSettings::NativeFormat)
    {
        QGridLayout* formGridLayout = new QGridLayout(this);
		setFont(instruments::mainFont());

        editUsername = new QLineEdit(this);

        labelUsername = new QLabel(this);
        labelUsername->setText("Имя пользователя");
        labelUsername->setBuddy(editUsername);

        editPassword = new QLineEdit(this);
        editPassword->setEchoMode(QLineEdit::Password);

        labelPassword = new QLabel(this);
        labelPassword->setText("Пароль");
        labelPassword->setBuddy(editPassword);

		labelError = new QLabel();

		chbox = new QCheckBox("Запомнить", this);

        buttons = new QDialogButtonBox(this);
        buttons->addButton(QDialogButtonBox::Ok);
        buttons->addButton(QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText("Подтвердить");
        buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");

        connect(buttons->button(QDialogButtonBox::Cancel), SIGNAL(clicked()), this, SLOT(reject()));
        connect(buttons->button(QDialogButtonBox::Ok), SIGNAL(clicked()), this, SLOT(slotAcceptLogin()));

        formGridLayout->addWidget(labelUsername, 0, 0);
        formGridLayout->addWidget(editUsername, 0, 1);
        formGridLayout->addWidget(labelPassword, 1, 0);
        formGridLayout->addWidget(editPassword, 1, 1);
		formGridLayout->addWidget(labelError, 2, 0, 1, 2);
		formGridLayout->addWidget(chbox, 3, 1);
        formGridLayout->addWidget(buttons, 4, 0, 1, 2);

        setWindowTitle("Авторизация");
        setWindowFlags(Qt::SplashScreen);
        setModal(true);
    }
    void setUsername(QString username)
    {
        editUsername->setText(username);
        editPassword->setFocus();
    }
    void setPassword(QString password)
    {
        editPassword->setText(password);
    }
signals:
    void rememberPassword(bool remember_password);
public slots:
    void slotAcceptLogin()
    {
        QString username = editUsername->text();
        QString password = editPassword->text();
		QString real_username = login_settings.value("username").toString();
		QString real_password = login_settings.value("password").toString();
		if(!username.isEmpty())
		{
			if((real_username == username) && (real_password == password))
			{
				emit rememberPassword(chbox->checkState() == Qt::Unchecked);
				accept();
			}
			labelError->setText("Неверное имя пользователя или пароль");
		}
		else
			labelError->setText("Введите имя пользователя");
    }
};
#endif //#ifndef LOGINDIALOG_H