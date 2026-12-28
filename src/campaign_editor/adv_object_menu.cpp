#include "stdafx.h"

#include "adv_object_menu.h"

#include "campaign_editor_strings.h"
#include "resource.h"

VA(0x00422b50, 0x135)
void track_adv_object_menu(CWnd& window, CPoint point, t_handler_1<CMenu*> add_items)
{
	CMenu menu;

	if (menu.CreatePopupMenu() && menu.AppendMenu(MF_STRING, ID_EDIT_PROPERTIES, k_context_menu_properties_str.c_str())
	    && menu.AppendMenu(MF_STRING, ID_EDIT_DELETE, k_context_menu_delete_str.c_str()))
	{
		add_items(&menu);
		menu.TrackPopupMenu(TPM_RIGHTBUTTON, point.x, point.y, &window);
	}
}
