#include "stdafx.h"

#include "edit_ownable_scriptable_stationary_adv_object.h"

#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"
#include "editor_ownable_scriptable_stationary_adv_object_events_page.h"
#include "mfc_control_item_insert_failure.h"
#include "ownable_owner_pane.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The page with the owner.
	//
	// Evidence: the names of the two classes stand in the type information. The names
	// of the members are ours.
	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_editor_ownable_scriptable_stationary_adv_object& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_ownable_scriptable_stationary_adv_object& m_object;
		t_edit_adv_object_context const&                   m_context;
		bool                                               m_modified;
		t_player_color                                     m_owner;
		t_owned_ptr<t_ownable_owner_pane>                  m_owner_pane;
		t_dialog_template                                  m_dialog_template;
	};

	class t_properties_sheet : public CPropertySheet
	{
	public:
		t_properties_sheet(CWnd* parent, t_editor_ownable_scriptable_stationary_adv_object& object,
		                   t_edit_adv_object_context const& context);
		~t_properties_sheet()
		{
			RemovePage(m_events_page.get());
			RemovePage(m_general_page.get());
		}

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_events_page->is_modified();
		}

	private:
		t_owned_ptr<t_general_page>                                                m_general_page;
		t_owned_ptr<t_editor_ownable_scriptable_stationary_adv_object_events_page> m_events_page;
	};
}

VA(0x0052b830, 0x11f)
t_general_page::t_general_page(t_editor_ownable_scriptable_stationary_adv_object& object,
                               t_edit_adv_object_context const&                   context)
	: m_object(object), m_context(context), m_modified(false)
{
	create_dialog_template(IDD_OWNABLE_SCRIPTABLE_GENERAL, "ownable_scriptable_properties_general", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

void t_general_page::DoDataExchange(CDataExchange* pDX)
{
	if (pDX->m_bSaveAndValidate && !m_owner_pane->UpdateData())
		pDX->Fail();
}

VA(0x0052b9e0, 0xb1)
BOOL t_general_page::OnInitDialog()
{
	m_modified = false;
	m_owner = m_object.get_owner();

	BOOL result = CPropertyPage::OnInitDialog();

	m_owner_pane.reset(new t_ownable_owner_pane(this, m_owner, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_owner_pane);
	return result;
}

VA(0x0052baa0, 0x2b)
void t_general_page::OnOK()
{
	CPropertyPage::OnOK();
	if (m_owner != m_object.get_owner())
	{
		m_modified = true;
		m_object.set_owner(m_owner);
	}
}

VA(0x0052bad0, 0x275)
t_properties_sheet::t_properties_sheet(CWnd* parent, t_editor_ownable_scriptable_stationary_adv_object& object,
                                       t_edit_adv_object_context const& context)
	: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
	  m_general_page(new t_general_page(object, context)),
	  m_events_page(new t_editor_ownable_scriptable_stationary_adv_object_events_page(object, context))
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW;
	AddPage(m_general_page.get());
	AddPage(m_events_page.get());
}

VA(0x0052bf10, 0x100)
bool edit_ownable_scriptable_stationary_adv_object(CWnd* parent, t_editor_ownable_scriptable_stationary_adv_object& object,
                                                   t_edit_adv_object_context const& context)
{
	t_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
