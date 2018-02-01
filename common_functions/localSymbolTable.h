#ifndef LOCALSYMBOLTABLE_H
#define LOCALSYMBOLTABLE_H


#include <vector>
#include "instruments.h"

struct Var	//структура переменных
{
	Var(QString _name= "", QString _type = "", std::vector<std::wstring> _value = std::vector<std::wstring>())
		: name(_name), type(_type), value(_value)
	{
	}
	QString name;
	QString type;
	std::vector<std::wstring> value;
};

class localSymbolTable
{
public:
	localSymbolTable* Next;
	localSymbolTable* Prev;
	std::vector<Var> SymbolTable;
	localSymbolTable(localSymbolTable *lst)
	{
		Next = NULL;
		Prev = lst;
	}

	~localSymbolTable()
	{
		if( Prev )
			Prev->Next = NULL;
	}
};
#endif LOCALSYMBOLTABLE_H