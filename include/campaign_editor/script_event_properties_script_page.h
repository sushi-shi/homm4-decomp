// The page of the properties of an event that shows its script.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef SCRIPT_EVENT_PROPERTIES_SCRIPT_PAGE_H
#define SCRIPT_EVENT_PROPERTIES_SCRIPT_PAGE_H

#include "create_script_action.h"
#include "dialog_template_data.h"
#include "editor_script_event.h"
#include "owned_ptr.h"

class t_script_event_properties_script_page : public CPropertyPage
{
public:
	t_script_event_properties_script_page(t_editor_script_event& event, t_script_context script_context,
	                                      t_edit_script_context_info const& context);
	~t_script_event_properties_script_page();

	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	t_script_context                  m_script_context;
	t_edit_script_context_info const& m_context;
	t_editor_script_event&            m_event;
	bool                              m_modified;
	t_owned_ptr<t_script_action_pane> m_script_pane;
	t_dialog_template                 m_dialog_template;
}; // SIZE(t_script_event_properties_script_page, 0xa4)

#endif
