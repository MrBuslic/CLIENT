#ifndef TESTOPTIONS_DLG_H
#define TESTOPTIONS_DLG_H

#include "testOptionsDlg_ui.h"


////Функция преобразования из QMap в QVariantList
int QHashToQVariantList(const QHash<QString, QStringList>& m_map, QVariantList& v_list);

/**
 *	\brief Диалог настройки списка тестируемых устройств
 *
 *	Диалог предназначен для настройки выборочного тестирования модулей и устройств МКПА.
 */
class testOptionsDialog : public QDialog
{
	Q_OBJECT
private:
	friend testOptionsDlg_ui<testOptionsDialog>;
public:
	///Тип хранилища данных модулях и устройствах внутри модулей
	typedef QHash<QString, QStringList> MODULES_LIST;

	testOptionsDialog(QWidget* parent = 0);
	
	/**
	 *	\brief Создание дерева модулей
	 *
	 *	Дерево модулей заполняется данными из #AppServer::Modules()
	 */
	void buildTree();

	/**
	 *	\brief Сохранение текущего выбора тестируемых модулей
	 *
	 *	Сохраняется список отмеченных пользователем модулей и устройств (#cur_modules) для возможного последуего восстановления
	 */
	void SaveModules()
	{
		tmp_modules = cur_modules;
	}
	/**
	 *	\brief Восстановление списка выбранных пользователем модулей и устройств
	 */
	void RestoreModules()
	{
		cur_modules = tmp_modules;
		setTreeStates();
	}
	/**
	 *	\brief Возвращение списка тестируемых модулей и устройств
	 *	\param count - размер списка
	 *	\return Список тестируемых модулей и устройств
	 */
	QVariantList GetModulesForTest(int& count)
	{
		QVariantList res;
		count = QHashToQVariantList(cur_modules, res);

		return res;
	}
private:
	/**
	 *	\brief Установка соответствующих состояний элементов дерева
	 *
	 *	Состояние элемента (вкл/выкл) зависит от содержимого #cur_modules, которое может быть восстановлено или взято из предварительных настроек
	 */
	void setTreeStates();
private:
	///Настройка графического интерфейса диалога
	testOptionsDlg_ui<testOptionsDialog> ui;
public slots:
	/**
	 *	\brief Обработчик события изменения состояния элемента дерева модулей
	 *
	 *	При изменении состояния дерева, новое состояние запоминается в списке состояний #cur_modules
	 *	\param item - укзатель на изменившийся элемент дерева
	 *	\column - номер столбца дерева, в котором произошло изменение
	 */
	void checkItem( QTreeWidgetItem * item, int column );
	/**
	 *	\brief Обработчик события нажатия кнопки "Отменить все"
	 *
	 *	Очищает список состояний модулей и устройств. Также отменят все выбранные элементы дерева
	 */
	void uncheckStates();
	 /**
	 *	\brief Обработчик события нажатия кнопки "Выбрать все"
	 *
	 *	Добавляет все модули в список состояний модулей и устройств. Также выбирает все выбранные элементы дерева
	 */
	void checkStates();
private:
	///Список состояний модулей и устройств
	MODULES_LIST cur_modules;
	///Временный список состояний модулей и устройств, для возможности восстановления предыдущих состояний
	MODULES_LIST tmp_modules;
};
#endif