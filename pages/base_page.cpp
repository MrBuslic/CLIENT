#include "base_page.h"

base_page::base_page(QWidget* parent) : QWidget(parent), parent_widget(parent)
{
}

base_page::~base_page()
{
}

void base_page::AddWidgetsToPanel()
{
	try
	{
		ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parent_widget);
		if(main_page)
		{
			foreach(auto widg, w_list)
				main_page->ui.InsertPanelWidget(widg.first, widg.second);
		}
	}
	CATCH_EXCEPTION("base_page::AddWidgetsToPanel()");
}
void base_page::RemoveWidgetsFromPanel()
{
	try
	{
		ConfigDialog* main_page = dynamic_cast<ConfigDialog*>(parent_widget);
		if(main_page)
			for(int i = w_list.count() - 1; i >= 0; --i)
				main_page->ui.RemovePanelWidget(w_list[i].second);
	}
	CATCH_EXCEPTION("base_page::RemoveWidgetsFromPanel()");
}