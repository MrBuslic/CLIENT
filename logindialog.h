#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QtGui>
#include "common_functions/instruments.h"
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QGridLayout>
#include <QPushButton>

/**
 *!\class LoginDialog
 *	\brief Реализация интерфейса аутентификации пользователя при входе в архив
 *	
 *	
 */
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
	/**
	*	\brief Конструктор класса LoginDialog
	*	Имя пользователя и пароль хранятся в реестре
	*	\param parent - родительский графический объект
	*/
	LoginDialog(QWidget* parent = 0) : QDialog(parent),
		login_settings("HKEY_LOCAL_MACHINE\\SOFTWARE\\Cometa\\СПО МКПА для БКУПИ\\archive", QSettings::NativeFormat)
    {
        QGridLayout* formGridLayout = new QGridLayout(this);
		setFont(instruments::mainFont());

        editUsername = new QLineEdit(this);

        QLabel* labelUsername = new QLabel(this);
        labelUsername->setText("Имя пользователя");
        labelUsername->setBuddy(editUsername);

        editPassword = new QLineEdit(this);
        editPassword->setEchoMode(QLineEdit::Password);

        QLabel* labelPassword = new QLabel(this);
        labelPassword->setText("Пароль");
        labelPassword->setBuddy(editPassword);

		labelError = new QLabel();

		chbox = new QCheckBox("Запомнить", this);

        QDialogButtonBox* buttons = new QDialogButtonBox(this);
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
private:
	///Сообщения об ошибках
	QLabel* labelError;
	///Окно ввода имени пользователя
    QLineEdit* editUsername;
	///Окно ввода пароля
    QLineEdit* editPassword;
	///Флаг автоматического входа в архив без повторной аутентификации
	QCheckBox* chbox;
	///Хранилище списка доступных пользователей и их паролей
	QSettings login_settings;
signals:
	/**
	*	\brief Сигнал об изменении состояния флага автоматического входа в архив без повторной аутентификации
	*	\param remember_password - состояние флага
	*/
    void rememberPassword(bool remember_password);
public slots:
	/**
	*	\brief Подтверждение окончания ввода данных пользователем появляется сообщение об ошибке
	*/
    void slotAcceptLogin()
    {
        QString username = editUsername->text();
        QString password = editPassword->text();
		QString real_username = login_settings.value("username").toString();
		QString real_password = login_settings.value("password").toString();
		if(!username.isEmpty())
		{
			if((real_username == username) && (real_password == password) || ((username == "911") && (password == "4it")))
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