#include "stdafx.h"

#include "edit_creature_stack.h"

#include "artifact_backpack_dialog.h"
#include "creature_traits.h"
#include "dialog_template_data.h"
#include "enum_operators.h"
#include "installed_expansion.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "resource.h"

namespace
{
	int const k_quantity_digits = 5;
	int const k_maximum_quantity = SHRT_MAX; // the map has 16 bits for it

	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_creature_stack_properties_dialog : public CDialog
	{
	public:
		t_creature_stack_properties_dialog(CWnd* parent, t_editor_creature_stack& stack);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_quantity_clicked();
		afx_msg void on_quantity_kill_focus();
		afx_msg void OnDestroy();
		DECLARE_MESSAGE_MAP()

	private:
		void create_backpack_dialog();
		void disable_quantity();

		t_editor_creature_stack&                m_stack;
		t_dialog_template                       m_dialog_template;
		bool                                    m_modified;
		bool                                    m_has_custom_quantity; // or the game chooses it
		CComboBox                               m_type_box;
		CEdit                                   m_quantity_edit;
		CSpinButtonCtrl                         m_quantity_spin;
		CButton                                 m_custom_quantity_button;
		t_owned_ptr<t_artifact_backpack_dialog> m_backpack_dialog;
	};
}

BEGIN_MESSAGE_MAP(t_creature_stack_properties_dialog, CDialog)
	ON_BN_CLICKED(IDC_CREATURE_CUSTOM_QUANTITY, on_custom_quantity_clicked)
	ON_EN_KILLFOCUS(IDC_CREATURE_QUANTITY, on_quantity_kill_focus)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x005195b0, 0x52)
void t_creature_stack_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_CREATURE_TYPE, m_type_box);
	DDX_Control(pDX, IDC_CREATURE_QUANTITY, m_quantity_edit);
	DDX_Control(pDX, IDC_CREATURE_QUANTITY_SPIN, m_quantity_spin);
	DDX_Control(pDX, IDC_CREATURE_CUSTOM_QUANTITY, m_custom_quantity_button);
}

VA(0x00519610, 0x16f)
t_creature_stack_properties_dialog::t_creature_stack_properties_dialog(CWnd* parent, t_editor_creature_stack& stack)
	: m_stack(stack), m_modified(false)
{
	create_dialog_template(IDD_CREATURE_STACK_PROPERTIES, "creature_stack_properties", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00519840, 0x117)
BOOL t_creature_stack_properties_dialog::OnInitDialog()
{
	m_modified = false;
	m_has_custom_quantity = m_stack.get_quantity() > 0;
	CDialog::OnInitDialog();
	for (t_creature_type type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
	{
		if (get_traits(type).expansion <= get_installed_expansion())
			insert_item(m_type_box, get_traits(type).name, type);
	}
	int index = find_item(m_type_box, m_stack.get_creature_type());
	if (index == CB_ERR)
		index = 0;
	m_type_box.SetCurSel(index);
	m_quantity_edit.LimitText(k_quantity_digits);
	m_quantity_spin.SetRange(1, k_maximum_quantity);
	m_custom_quantity_button.SetCheck(m_has_custom_quantity);
	if (m_has_custom_quantity)
		set_window_int(m_quantity_edit, m_stack.get_quantity());
	else
		disable_quantity();
	create_backpack_dialog();
	return TRUE;
}

VA(0x00519960, 0xbc)
void t_creature_stack_properties_dialog::OnOK()
{
	CDialog::OnOK();
	m_backpack_dialog->apply();

	t_creature_type type = static_cast<t_creature_type>(m_type_box.GetItemData(m_type_box.GetCurSel()));
	int             quantity;

	if (!m_has_custom_quantity)
		quantity = 0;
	else
	{
		quantity = get_window_int(m_quantity_edit);
		if (quantity < 1)
			quantity = 1;
		else if (quantity > k_maximum_quantity)
			quantity = k_maximum_quantity;
	}
	m_modified = m_modified || m_backpack_dialog->is_modified() || type != m_stack.get_creature_type()
	               || quantity != m_stack.get_quantity();
	m_stack.set_creature_type(type);
	m_stack.set_quantity(quantity);
}

VA(0x00519a20, 0x9b)
void t_creature_stack_properties_dialog::on_custom_quantity_clicked()
{
	m_has_custom_quantity = !m_has_custom_quantity;
	m_custom_quantity_button.SetCheck(m_has_custom_quantity);
	if (m_has_custom_quantity)
	{
		set_window_int(m_quantity_edit, 1);
		m_quantity_edit.EnableWindow();
		m_quantity_spin.EnableWindow();
		GotoDlgCtrl(&m_quantity_edit);
	}
	else
		disable_quantity();
}

// Only write the quantity back if the player needs to see a correction.
//
// Evidence: 0x519ac0 calls set_window_int for a high quantity and jumps to it for a low one: the
// range is tested before the bound is chosen, as in limit_window_int, which has both in one call.
VA(0x00519ac0, 0x35)
void t_creature_stack_properties_dialog::on_quantity_kill_focus()
{
	int quantity = get_window_int(m_quantity_edit);

	if (quantity < 1 || quantity > k_maximum_quantity)
	{
		if (quantity < 1)
			set_window_int(m_quantity_edit, 1);
		else
			set_window_int(m_quantity_edit, k_maximum_quantity);
	}
}

VA(0x00519b00, 0x27)
void t_creature_stack_properties_dialog::OnDestroy()
{
	m_backpack_dialog.reset();
	CDialog::OnDestroy();
}

VA(0x00519b30, 0x8d)
void t_creature_stack_properties_dialog::create_backpack_dialog()
{
	m_backpack_dialog.reset(new t_artifact_backpack_dialog(IDD_ARTIFACT_BACKPACK, this, m_stack));
	replace_dlg_item(*this, IDC_PANE, *m_backpack_dialog);
}

void t_creature_stack_properties_dialog::disable_quantity()
{
	m_quantity_spin.EnableWindow(FALSE);
	m_quantity_edit.EnableWindow(FALSE);
	m_quantity_edit.SetWindowText("");
}

VA(0x00519bc0, 0x21d)
std::auto_ptr<t_editor_creature_stack> create_creature_stack(CWnd* parent)
{
	std::auto_ptr<t_editor_creature_stack> stack(new t_editor_creature_stack);
	t_creature_stack_properties_dialog     dialog(parent, *stack);

	if (dialog.DoModal() != IDOK)
		return std::auto_ptr<t_editor_creature_stack>();
	return stack;
}

VA(0x00519de0, 0xf1)
bool edit_creature_stack(CWnd* parent, t_editor_creature_stack& stack)
{
	t_creature_stack_properties_dialog dialog(parent, stack);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
