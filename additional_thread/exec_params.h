#ifndef EXE_PARAMS_H
#define EXE_PARAMS_H
#include <QtCore>

/**
 *!\class ExecParams
 *	 Параметры исполнения директивы
 */
struct ExecParams
{
public:
	/*
	*	Режим исполнения:
	*	AM - автоматический
	*	DM - диалоговой
	*	ED - исполнение из редактора
	*/
	enum threadMode {AM = 0, DM, ED};
	/**
	 *	\brief Конструктор класса ExecParams
	 *	\param _name - имя директивы
	 *	\param _header - заголовок директивы
	 *	\param _mode - режим исполнения
	 *	\param _values - значения параметров
	 *	\param show_values - отображаемые значения параметров
	 *	\param logging - флаг протоколирования
	 *	\param unblock_gui - флаг блокировки графического потока(true- разблокирован, false - заблокирован). 
	 *	По умолчанию заблокирован.
	 */
	ExecParams(QString _name = "", QString _header = "", threadMode _mode = AM, QVariantList _values = QVariantList(), QStringList show_values = QStringList(), bool _logging = false, bool unblock_gui = false) :
		name(_name), header(_header), mode(_mode), values(_values), showValues(show_values), logging(_logging), unblockGui(unblock_gui)
	{}
	///Имя директивы
	QString name;
	///Заголовок директивы
	QString header;
	///Режим исполнения
	threadMode mode;
	///Значения параметров
	QVariantList values;
	///Отображаемые значения параметров
	QStringList showValues;
	///Флаг протоколирования
	bool logging;
	///Флаг блокировки графического потока
	bool unblockGui;
};

#endif