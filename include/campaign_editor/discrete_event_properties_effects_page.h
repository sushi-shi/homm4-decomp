// The page of the properties of an event with its message, and with the materials that it gives to
// the player or takes away.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef DISCRETE_EVENT_PROPERTIES_EFFECTS_PAGE_H
#define DISCRETE_EVENT_PROPERTIES_EFFECTS_PAGE_H

#include "dialog_template_data.h"
#include "editor_discrete_event.h"

class t_discrete_event_properties_effects_page : public CPropertyPage
{
public:
	t_discrete_event_properties_effects_page(t_editor_discrete_event& event);

	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	struct t_material_controls
	{
		CEdit           amount_edit;
		CSpinButtonCtrl amount_spin;
		CButton         give_button;
		CButton         take_button;
	};

	t_dialog_template        m_dialog_template;
	t_editor_discrete_event& m_event;
	bool                     m_modified;
	CEdit                    m_message_edit;
	t_material_controls      m_controls[k_material_count];
}; // SIZE(t_discrete_event_properties_effects_page, 0x764)

#endif
