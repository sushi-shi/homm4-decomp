#include "stdafx.h"

#include "discrete_event_properties_effects_page.h"

#include "convert_newlines.h"
#include "mfc_control_item_insert_failure.h"
#include "resource.h"

namespace
{
	struct t_material_control_ids
	{
		int amount_edit;
		int amount_spin;
		int give_button;
		int take_button;
	};

	t_material_control_ids const k_control_ids[k_material_count] = {
		{IDC_GOLD_AMOUNT, IDC_GOLD_SPIN, IDC_GIVE_GOLD, IDC_TAKE_GOLD},
		{IDC_WOOD_AMOUNT, IDC_WOOD_SPIN, IDC_GIVE_WOOD, IDC_TAKE_WOOD},
		{IDC_ORE_AMOUNT, IDC_ORE_SPIN, IDC_GIVE_ORE, IDC_TAKE_ORE},
		{IDC_CRYSTAL_AMOUNT, IDC_CRYSTAL_SPIN, IDC_GIVE_CRYSTAL, IDC_TAKE_CRYSTAL},
		{IDC_SULFUR_AMOUNT, IDC_SULFUR_SPIN, IDC_GIVE_SULFUR, IDC_TAKE_SULFUR},
		{IDC_MERCURY_AMOUNT, IDC_MERCURY_SPIN, IDC_GIVE_MERCURY, IDC_TAKE_MERCURY},
		{IDC_GEMS_AMOUNT, IDC_GEMS_SPIN, IDC_GIVE_GEMS, IDC_TAKE_GEMS},
	};

	// The material whose amount stands in a control. k_material_count: none.
	int find_amount_edit(int id)
	{
		int i;

		for (i = 0; i < k_material_count; i++)
		{
			if (k_control_ids[i].amount_edit == id)
				break;
		}
		return i;
	}
}

VA(0x004da6f0, 0x149)
t_discrete_event_properties_effects_page::t_discrete_event_properties_effects_page(t_editor_discrete_event& event)
	: m_event(event), m_changed(false)
{
	create_dialog_template(IDD_EVENT_EFFECTS, "discrete_event_properties_effects", m_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_template.get();
}

VA(0x004da9e0, 0x71)
void t_discrete_event_properties_effects_page::DoDataExchange(CDataExchange* pDX)
{
	int i;

	DDX_Control(pDX, IDC_EVENT_MESSAGE, m_message_edit);
	for (i = 0; i < k_material_count; i++)
	{
		t_material_controls&          controls = m_controls[i];
		t_material_control_ids const& ids = k_control_ids[i];

		DDX_Control(pDX, ids.amount_edit, controls.amount_edit);
		DDX_Control(pDX, ids.amount_spin, controls.amount_spin);
		DDX_Control(pDX, ids.give_button, controls.give_button);
		DDX_Control(pDX, ids.take_button, controls.take_button);
	}
}

VA(0x004daa60, 0x86)
BOOL t_discrete_event_properties_effects_page::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (lParam != 0 && HIWORD(wParam) == EN_KILLFOCUS)
	{
		int i = find_amount_edit(LOWORD(wParam));

		if (i < k_material_count)
		{
			limit_window_int(m_controls[i].amount_edit, 0, get_material_range(t_material(i)).maximum);
			return true;
		}
	}
	return CPropertyPage::OnCommand(wParam, lParam);
}

VA(0x004daaf0, 0x188)
BOOL t_discrete_event_properties_effects_page::OnInitDialog()
{
	m_changed = false;

	BOOL result = CPropertyPage::OnInitDialog();
	int  i;

	set_window_text(m_message_edit, add_carriage_returns(m_event.get_message()));
	for (i = 0; i < k_material_count; i++)
	{
		t_material_controls& controls = m_controls[i];
		int                  maximum = get_material_range(t_material(i)).maximum;
		int                  amount = m_event.get_materials()[i];
		bool                 is_taken = amount < 0;
		int                  digit_count;
		int                  rest;

		if (is_taken)
			amount = -amount;
		digit_count = 0;
		for (rest = maximum; rest != 0; rest /= 10)
			digit_count++;
		controls.amount_edit.LimitText(digit_count);
		set_window_int(controls.amount_edit, amount);
		controls.amount_spin.SetRange(0, __min(maximum, UD_MAXVAL));
		(is_taken ? controls.take_button : controls.give_button).SetCheck(true);
	}
	return result;
}

VA(0x004dac80, 0x1ab)
void t_discrete_event_properties_effects_page::OnOK()
{
	CPropertyPage::OnOK();

	std::string message;
	int         i;

	remove_carriage_returns(get_window_text(m_message_edit)).swap(message);
	if (message != m_event.get_message())
	{
		m_changed = true;
		m_event.set_message(message);
	}
	for (i = 0; i < k_material_count; i++)
	{
		t_material_controls& controls = m_controls[i];
		int                  amount = get_window_int(controls.amount_edit, 0, get_material_range(t_material(i)).maximum);

		if (controls.take_button.GetCheck())
			amount = -amount;

		if (amount != m_event.get_materials()[i])
		{
			m_changed = true;
			m_event.get_materials()[i] = amount;
		}
	}
}
