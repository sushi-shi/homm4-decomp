#include "stdafx.h"

#include "edit_gateway.h"

#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "editor_gateway.h"
#include "is_blank.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The name of a gateway: a random one, which the object keeps as an empty text, or one that
	// the map's maker types.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_gateway_properties_dialog : public CDialog
	{
	public:
		t_gateway_properties_dialog(CWnd* parent, t_editor_gateway& object);

		bool is_changed() const
		{
			return m_changed;
		}

	protected:
		afx_msg void on_name_change();
		afx_msg void on_name_type_clicked();
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		DECLARE_MESSAGE_MAP()

	private:
		t_editor_gateway&        m_object;
		bool                     m_changed;
		t_owned_ptr<DLGTEMPLATE> m_template;
		bool                     m_is_custom;
		bool                     m_ok_enabled;
		CButton                  m_ok_button;
		CButton                  m_random_button;
		CButton                  m_custom_button;
		CEdit                    m_name_edit;
	};
}

BEGIN_MESSAGE_MAP(t_gateway_properties_dialog, CDialog)
	ON_EN_CHANGE(IDC_NAME, on_name_change)
	ON_BN_CLICKED(IDC_RANDOM_NAME, on_name_type_clicked)
	ON_BN_CLICKED(IDC_CUSTOM_NAME, on_name_type_clicked)
END_MESSAGE_MAP()

VA(0x0051d900, 0x2e6)
t_gateway_properties_dialog::t_gateway_properties_dialog(CWnd* parent, t_editor_gateway& object)
	: m_object(object), m_changed(false)
{
	t_dialog_template_data data(IDD_GATEWAY_PROPERTIES);

	translate(data, "gateway_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_template);
	if (!InitModalIndirect(m_template.get(), parent))
		throw t_constructor_failure<t_gateway_properties_dialog>();
}

VA(0x0051de00, 0x4f)
void t_gateway_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDOK, m_ok_button);
	DDX_Control(pDX, IDC_RANDOM_NAME, m_random_button);
	DDX_Control(pDX, IDC_CUSTOM_NAME, m_custom_button);
	DDX_Control(pDX, IDC_NAME, m_name_edit);
}

VA(0x0051de50, 0x7c)
BOOL t_gateway_properties_dialog::OnInitDialog()
{
	m_changed = false;
	m_is_custom = false;

	BOOL               result = CDialog::OnInitDialog();
	std::string const& name = m_object.get_custom_name();
	bool               is_custom = !name.empty();

	(is_custom ? m_custom_button : m_random_button).SetCheck(1);
	if (is_custom)
	{
		m_ok_enabled = true;
		set_window_text(m_name_edit, name);
	}
	else
	{
		m_name_edit.EnableWindow(false);
	}
	m_is_custom = is_custom;
	return result;
}

VA(0x0051ded0, 0x133)
void t_gateway_properties_dialog::OnOK()
{
	CDialog::OnOK();

	std::string name;

	if (m_is_custom)
		get_window_text(m_name_edit).swap(name);
	if (name != m_object.get_custom_name())
	{
		m_changed = true;
		m_object.set_custom_name(name);
	}
}

// A name of the maker's own needs a letter that can be seen.
VA(0x0051e010, 0x151)
void t_gateway_properties_dialog::on_name_change()
{
	if (m_is_custom)
	{
		std::string name;

		get_window_text(m_name_edit).swap(name);

		bool enable = !is_blank(name);

		if (enable != m_ok_enabled)
		{
			m_ok_button.EnableWindow(enable);
			m_ok_enabled = enable;
		}
	}
}

VA(0x0051e170, 0x118)
void t_gateway_properties_dialog::on_name_type_clicked()
{
	if (m_custom_button.GetCheck())
	{
		if (!m_is_custom)
		{
			m_name_edit.EnableWindow(true);
			m_ok_enabled = false;
			m_ok_button.EnableWindow(false);
			m_is_custom = true;
			GotoDlgCtrl(&m_name_edit);
		}
	}
	else if (m_is_custom)
	{
		m_is_custom = false;
		if (!m_ok_enabled)
			m_ok_button.EnableWindow(true);
		set_window_text(m_name_edit, std::string());
		m_name_edit.EnableWindow(false);
	}
}

VA(0x0051e290, 0xd1)
bool edit_gateway(CWnd* parent, t_editor_gateway& object, t_edit_adv_object_context const& context)
{
	t_gateway_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_changed();
}
