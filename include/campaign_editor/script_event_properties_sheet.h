// The properties of an event of the editor's map: each kind of event has a sheet of its own, whose
// last page is the script.
//
// Evidence: both classes are in the type information. The names of the members and of the file are
// ours.
#ifndef SCRIPT_EVENT_PROPERTIES_SHEET_H
#define SCRIPT_EVENT_PROPERTIES_SHEET_H

#include <string>

#include "owned_ptr.h"
#include "script_event_properties_script_page.h"

// The sheet as its pages see it. A page whose input is not complete keeps the user from leaving
// with OK.
class t_event_properties_parent_sheet
{
public:
	virtual void disable_ok_button() = 0; // as often as enable_ok_button()
	virtual void enable_ok_button() = 0;

protected:
	~t_event_properties_parent_sheet()
	{
	}
}; // SIZE(t_event_properties_parent_sheet, 0x4)

class t_script_event_properties_sheet : public CPropertySheet, protected t_event_properties_parent_sheet
{
public:
	t_script_event_properties_sheet(CWnd* parent, std::string const& type_name, t_editor_script_event& event,
	                                t_script_context script_context, t_edit_script_context_info const& context);
	~t_script_event_properties_sheet();

	void add_pages(); // behind those of the derived class
	bool is_modified() const;

	virtual void disable_ok_button();
	virtual void enable_ok_button();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

private:
	t_owned_ptr<t_script_event_properties_script_page> m_script_page;
	int                                                m_ok_button_disable_count;
	CButton                                            m_ok_button;
}; // SIZE(t_script_event_properties_sheet, 0xd0)

#endif
