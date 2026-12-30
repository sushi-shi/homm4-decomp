#include "stdafx.h"

#include "edit_random_dwelling.h"

#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "editor_creature_dwelling.h"
#include "editor_ownable_scriptable_stationary_adv_object_events_page.h"
#include "linked_object_link_pane.h"
#include "mfc_control_item_insert_failure.h"
#include "ownable_owner_pane.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The page with the owner.
	//
	// Evidence: the names of the three classes stand in the type information. The names of the
	// members are ours.
	class t_owner_page : public CPropertyPage
	{
	public:
		t_owner_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_edit_adv_object_context const&   m_context;
		t_dialog_template                  m_dialog_template;
		t_editor_random_creature_dwelling& m_object;
		bool                               m_modified;
		t_player_color                     m_owner;
		t_owned_ptr<t_ownable_owner_pane>  m_owner_pane;
	};

	// The page that ties the dwelling to a player or to a town, for the type of its creature.
	class t_linkage_page : public CPropertyPage
	{
	public:
		t_linkage_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_edit_adv_object_context const&       m_context;
		t_dialog_template                      m_dialog_template;
		t_editor_random_creature_dwelling&     m_object;
		bool                                   m_modified;
		t_owned_ptr<t_linked_object_link_pane> m_link_pane;
	};

	class t_properties_sheet : public CPropertySheet
	{
	public:
		t_properties_sheet(CWnd* parent, t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);
		~t_properties_sheet()
		{
			RemovePage(m_events_page.get());
			RemovePage(m_linkage_page.get());
			RemovePage(m_owner_page.get());
		}

		bool is_modified() const
		{
			return m_owner_page->is_modified() || m_linkage_page->is_modified() || m_events_page->is_modified();
		}

	private:
		t_owned_ptr<t_owner_page>                                                  m_owner_page;
		t_owned_ptr<t_linkage_page>                                                m_linkage_page;
		t_owned_ptr<t_editor_ownable_scriptable_stationary_adv_object_events_page> m_events_page;
	};
}

VA(0x0052f5d0, 0x11f)
t_owner_page::t_owner_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
	: m_context(context), m_object(object), m_modified(false)
{
	create_dialog_template(IDD_RANDOM_DWELLING_OWNER, "random_dwelling_properties_owner", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

void t_owner_page::DoDataExchange(CDataExchange* pDX)
{
	if (pDX->m_bSaveAndValidate && !m_owner_pane->UpdateData())
		pDX->Fail();
}

VA(0x0052f780, 0xb1)
BOOL t_owner_page::OnInitDialog()
{
	m_owner = m_object.get_owner();
	CPropertyPage::OnInitDialog();
	m_owner_pane.reset(new t_ownable_owner_pane(this, m_owner, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_owner_pane);
	return TRUE;
}

VA(0x0052f840, 0x3c)
void t_owner_page::OnOK()
{
	CPropertyPage::OnOK();
	if (m_owner != m_object.get_owner())
	{
		m_modified = true;
		m_object.set_owner(m_owner);
	}
}

VA(0x0052f880, 0x11f)
t_linkage_page::t_linkage_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
	: m_context(context), m_object(object), m_modified(false)
{
	create_dialog_template(IDD_RANDOM_DWELLING_LINKAGE, "random_dwelling_properties_linkage", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

VA(0x0052fa30, 0xaf)
BOOL t_linkage_page::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	m_link_pane.reset(new t_linked_object_link_pane(this, m_object, m_context));
	replace_dlg_item(*this, IDC_PANE, *m_link_pane);
	m_link_pane->SetFocus();
	return FALSE;
}

VA(0x0052fae0, 0x20)
void t_linkage_page::OnOK()
{
	CPropertyPage::OnOK();
	if (m_link_pane->apply())
		m_modified = true;
}

VA(0x0052fb00, 0x28e)
t_properties_sheet::t_properties_sheet(CWnd* parent, t_editor_random_creature_dwelling& object,
                                       t_edit_adv_object_context const& context)
	: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
	  m_owner_page(new t_owner_page(object, context)), m_linkage_page(new t_linkage_page(object, context)),
	  m_events_page(new t_editor_ownable_scriptable_stationary_adv_object_events_page(object, context))
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW;
	AddPage(m_owner_page.get());
	AddPage(m_linkage_page.get());
	AddPage(m_events_page.get());
}

VA(0x0052fe70, 0x13c)
bool edit_random_dwelling(CWnd* parent, t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
