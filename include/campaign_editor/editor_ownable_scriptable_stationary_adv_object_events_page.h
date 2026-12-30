#ifndef EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_EVENTS_PAGE_H
#define EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_EVENTS_PAGE_H

#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "edit_ownable_event.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"
#include "named_event_list_dialog.h"
#include "owned_ptr.h"
#include "resource.h"

// The page of a building's sheet with the events that scripts can trigger.
//
// Evidence: the class's name stands in the type information. The names of the file and of the
// members are ours. The compiler copied the constructor into both sheets, so it is in the header.
class t_editor_ownable_scriptable_stationary_adv_object_events_page : public CPropertyPage
{
public:
	t_editor_ownable_scriptable_stationary_adv_object_events_page(t_editor_ownable_scriptable_stationary_adv_object& object,
	                                                              t_edit_adv_object_context const& context)
		: m_object(object), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_OWNABLE_SCRIPTABLE_EVENTS, "ownable_scriptable_properties_events", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	typedef t_editor_ownable_scriptable_stationary_adv_object::t_triggerable_event_vector t_event_vector;
	typedef t_named_event_list_dialog<t_editor_ownable_triggerable_event>                 t_event_list_dialog;

	t_editor_ownable_scriptable_stationary_adv_object& m_object;
	t_edit_adv_object_context const&                   m_context;
	bool                                               m_modified;
	t_event_vector                                     m_events;
	t_owned_ptr<t_event_list_dialog>                   m_event_list;
	t_dialog_template                                  m_dialog_template;
}; // SIZE(t_editor_ownable_scriptable_stationary_adv_object_events_page, 0xb0)

#endif
