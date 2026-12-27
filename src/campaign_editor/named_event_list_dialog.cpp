#include "stdafx.h"

#include "named_event_list_dialog.h"

#include <iostream>

#include "resource.h"

BEGIN_MESSAGE_MAP(t_named_event_list_dialog_base, CDialog)
	ON_LBN_DBLCLK(IDC_EVENT_LIST, on_event_double_clicked)
	ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
	ON_BN_CLICKED(IDC_NEW_BUTTON, on_new_clicked)
	ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
	ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
	ON_LBN_SELCHANGE(IDC_EVENT_LIST, on_selection_changed)
	ON_WM_VKEYTOITEM()
END_MESSAGE_MAP()
