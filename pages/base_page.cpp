#include "base_page.h"

base_page::base_page(QWidget* parent) : QWidget(parent)
{
}

base_page::~base_page()
{
}

void base_page::AddWidgetsToPanel()
{
	try
	{
		ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parentWidget()->parent()->parent());
		if(main_page)
		{
			for(int i = 0, end = w_list.count(); i < end; ++i)
				main_page->ui.InsertPanelWidget(Loki::Field<0>(w_list[i]), Loki::Field<1>(w_list[i]));
		}
	}
	CATCH_EXCEPTION("base_page::AddWidgetsToPanel()");
}
void base_page::RemoveWidgetsFromPanel()
{
	try
	{
		ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parentWidget()->parent()->parent());
		if(main_page)
			for(int i = w_list.count() - 1; i >= 0; --i)
				main_page->ui.RemovePanelWidget(Loki::Field<1>(w_list[i]));
	}
	CATCH_EXCEPTION("base_page::RemoveWidgetsFromPanel()");
}