#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include "confdlg_ui.h"
#include "../logs/logs_model.h"
#include "../monitor/mko_monitor.h"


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
	Mko_Monitor* mko_monitor;
signals:
	void pageChanged(QString);
public slots:
	void toPage(QString pageName);
	 /**
	 *	\brief Тестирование МКПА после запуска
	 *
	 */
	void initTest();
	 /**
	 *	\brief Обработка сообщений от сервера с требованием подтверждения пользователя
	 *
	 *	\param Msg - сообщение с запросом на подтверждение
	 *	\param flag - указатель на результат подтверждения
	 */
	void userAccept(QString Msg, bool& flag);
	 /**
	 *	\brief Обработка сообщений от сервера о состоянии устройств
	 *
	 *	Производится обработка сообщения от сервера и запись текщуего состояния устройств в соответствующую модель #MKPA_state
	 *	\param device - идентификатор тестируемого устройства
	 *	\param Msg - сообщение с результатом тестирования устройства
	 */
	void changeDeviceStatus(QString device, QString Msg,QString time);
	/**
	*	\brief Функция добавления сообщения в Протокол
	*	\param str - сообщение
	*/
	void toProtocols(QString str)
	{
		LOGSMODEL::Instance().addProtocol(str);
	}
	/**
	*	\brief Функция добавления сообщения в Журнал
	*	\param str - сообщение
	*/
	void toLogs(QString str)
	{
		LOGSMODEL::Instance().addLog(str);
	}
	/**
	 *	\brief Обработка переключения режима
	 *	
	 *	При нажатии на пиктограммы режимов происходит их переключение. #changePage обрабатывает нажатие на пиктограмму и обеспечивает корректное переключение режима.
	 *	\param current - устанавливаемая страница режима
	 *	\param previous - предыдущая страница режима
	 */
	void changePage(QListWidgetItem *current, QListWidgetItem *previous);
	/**
	*	\brief Р¤РѕСЂРјРёСЂРѕРІР°РЅРёРµ Р¶СѓСЂРЅР°Р»Р°
	*	
	*	\param str - СЃС‚СЂРѕРєР° СЃ РёРЅС„РѕСЂРјР°С†РёРµР№
	*/
	void mko_log(const QString& str);
	/**
	 *	\brief РћР±СЂР°Р±РѕС‚РєР° РѕС€РёР±РѕРє РјРѕРЅРёС‚РѕСЂР°
	 *	
	 *	\param error - СЃС‚СЂРѕРєР°, СЃРѕРґРµСЂР¶Р°С‰Р°СЏ РёРЅС„РѕСЂРјР°С†РёСЋ РѕР± РѕС€РёР±РєРµ
	 */
	void mkoMonitorError(const QString& error);
private:
	QFile* statusLogFile;
	 /**
	 *	\brief Запись изменения состояния устройств в файл
	 *	
	 */
	void statusChangeToFile(const QString& time);
};



#endif
