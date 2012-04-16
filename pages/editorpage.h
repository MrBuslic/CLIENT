#ifndef EDITORPAGE_H
#define EDITORPAGE_H
#include "base_page.h"
#include "EditorPage_ui.h"
#include <QScriptEngine>
#include "../client_options.h"

/**
 *!\class EditorPage
 *	\brief Механизм управления страницей режима редактора
 *	
 */
class EditorPage: public base_page
{
	Q_OBJECT
public:
	///Конструктор класса EditorPage
	EditorPage(const ClientOptions* options, QWidget *parent = 0);
private:
	const ClientOptions* op;
	///Настройка графического интерфейса страницы
	EditorPage_ui ui;
	///Текст поля поиска
	QString findString;
signals:
	/**
	*	\brief Сигнал обновления описания функций
	*	\param funcDesc - описание функции в формате html
	*/
	void changeFuncDesc(const QString& funcDesc);
public slots:
	void closeFiles(bool& flag);
	void showFindReplaceWidget();
	void replaceText();
	void replaceAll();
	/**
	*	\brief Найти далее искомый текст в текущем открытом файле в редакторе
	*/
	void findNext();
	/**
	*	\brief Найти текст в текущем открытом файле в редакторе
	*/
	void findText();
	/**
	*	\brief Загрузка описания функции
	*/
	void make_function_desc();
	/**
	*	\brief Обработка сигнала нажатия элемента в списке ошибок
	*	\param index - ссылка на индекс в модели списка ошибок
	*/
	void errorListItemClick(const QModelIndex& index);
	/**
	*	\brief Проверка текущего списка файлов на наличие синтаксических ошибок
	*	Последовательно открывается каждый файл в редакторе при этом для каждого формируется список ошибок
	*/
	void openFilesAndShowErrors(QVariantMap filesWithErrors);
	/**
	*	\brief Создать пустой файл в редакторе
	*/
    void newFile();
	/**
	*	\brief Открыть файл в редакторе
	*/
    void open();
	/**
	*	\brief Закрытие вкладки с файлом в редакторе
	*	Если файл не был сохранен после последних изменений выводится сообщение с предложением сохраненить файл
	*/
    void closeTab(int index){ui.closeTab(index);}
	void actionCloseTab(){ui.closeTab(-1);}
	/**
	*	\brief Сохранение текущего открытого  в редакторе файла
	*/
	void save(){ui.save();}
	/**
	*	\brief Сохранение текущего открытого в редакторе файла под новым именем
	*/
    void saveAs(){ui.saveAs();}
	/**
	*	\brief Проверка текущего открытого в редакторе файла на наличие синтаксических ошибок
	*/
	void check();
	/**
	*	\brief Вставка текста из буфера редактора
	*/
	void paste()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->paste();
	}
	/**
	*	\brief Копирование выделенного текста в буфер редактора
	*/
	void copy()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->copy();
	}
	/**
	*	\brief Вырезка выделенного текста в редакторе
	*/
	void cut()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->cut();
	}
	/**
	*	\brief Подсказка ввода
	*	Выдает список доступных функций
	*/
	void autoCompleteFromAll()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->autoCompleteFromAPIs();
	}
	/**
	*	\brief Перемещение к парной скобке
	*/
	void moveToMatchingBrace()
	{
		if(ui.getCurrentTextEditor()!=NULL)	
			ui.getCurrentTextEditor()->moveToMatchingBrace();
	}
	/**
	*	\brief Обработка сигнала изменения файла после последнего сохранения
	*/
	void documentWasModified(){ui.documentWasModified();}
	/**
	*	\brief Принудительный вызов подсказки
	*	Вызывается по Ctrl+ "->", если каретка внутри скобок функции
	*/
    void callTip()
	{
		if(ui.getCurrentTextEditor()!=NULL)
			ui.getCurrentTextEditor()->callTip();
	}
	/**
	*	\brief Смена закладки
	*	также при переходе на др. закладку и обновляет список ошибок
	*	\param index - номер закладки
	*/
    void tabChanged(int index){ui.tabChanged(index);}
};

#endif