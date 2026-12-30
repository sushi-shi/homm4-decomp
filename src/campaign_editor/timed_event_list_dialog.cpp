#include "stdafx.h"

#include "timed_event_list_dialog.h"

#include "campaign_editor_strings.h"
#include "external_string.h"
#include "format_string.h"
#include "replace_keywords.h"
#include "resource.h"

VA(0x00647240, 0xf)
BOOL t_timed_event_listbox::BeginDrag(CPoint pt)
{
	m_nLast = LB_ERR;
	return TRUE;
}

// Retail bug: the two cursors are exchanged, so that the one for a forbidden place shows where the
// event can go.
VA(0x00647250, 0x84)
UINT t_timed_event_listbox::Dragging(CPoint pt)
{
	int  source = GetCurSel();
	int  destination = ItemFromPt(pt, FALSE);
	bool can_drop;

	if (destination != LB_ERR && source != LB_ERR && m_client.can_drop(*this, source, destination))
		can_drop = true;
	else
	{
		can_drop = false;
		destination = LB_ERR;
	}
	DrawInsert(destination);
	ItemFromPt(pt); // scrolls the list
	return can_drop ? DL_STOPCURSOR : DL_MOVECURSOR;
}

VA(0x006472e0, 0x58)
void t_timed_event_listbox::Dropped(int nSrcIndex, CPoint pt)
{
	DrawInsert(LB_ERR);
	if (nSrcIndex == LB_ERR)
		return;

	int destination = ItemFromPt(pt);

	if (destination != LB_ERR && destination != nSrcIndex && m_client.can_drop(*this, nSrcIndex, destination))
		m_client.on_drop(*this, nSrcIndex, destination);
}

VA(0x00647340, 0x1a)
bool t_timed_event_less::operator()(t_editor_timed_event const& left, t_editor_timed_event const& right) const
{
	return left.get_first_occurrence() < right.get_first_occurrence();
}

BEGIN_MESSAGE_MAP(t_timed_event_list_dialog_base, CDialog)
	ON_LBN_DBLCLK(IDC_TIMED_EVENT_LIST, on_event_double_clicked)
	ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
	ON_BN_CLICKED(IDC_NEW_BUTTON, on_new_clicked)
	ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
	ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
	ON_LBN_SELCHANGE(IDC_TIMED_EVENT_LIST, on_selection_changed)
	ON_WM_VKEYTOITEM()
END_MESSAGE_MAP()

VA(0x00647370, 0x1da)
std::string get_description(t_editor_timed_event const& event)
{
	return replace_keywords(k_timed_event_description_fmt_str, "%day", format_string("%i", event.get_first_occurrence()),
	                        "%event_name", event.get_name());
}
