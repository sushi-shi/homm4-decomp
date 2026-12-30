#include "precompiled.h"

#include "inventory.h"

#include <climits>

#include "control_items.h"
#include "creature_traits.h"
#include "editor_creature_stack.h"
#include "editor_layout.h"
#include "enum_operators.h"
#include "installed_expansion.h"

namespace
{
	using namespace dialogs;
	using namespace editor;

	i32 const k_quantity_digits = 5;
	i32 const k_maximum_quantity = SHRT_MAX; // the map has 16 bits for it

	class t_creature_stack_properties_dialog : public Dialog
	{
	public:
		explicit t_creature_stack_properties_dialog(t_editor_creature_stack& stack);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void on_custom_quantity_clicked();
		void on_quantity_kill_focus();

	private:
		void create_backpack_dialog();
		void disable_quantity();

		t_editor_creature_stack& m_stack;
		bool                     m_modified;
		bool                     m_has_custom_quantity; // or the game chooses it
		Combo&                   m_type_box;
		Edit&                    m_quantity_edit;
		Spin&                    m_quantity_spin;
		Button&                  m_custom_quantity_button;
		t_backpack               m_backpack_dialog;
	};

	t_creature_stack_properties_dialog::t_creature_stack_properties_dialog(t_editor_creature_stack& stack)
		: Dialog(IDD_CREATURE_STACK_PROPERTIES), m_stack(stack), m_modified(false), m_has_custom_quantity(false),
		  m_type_box(get<Combo>(IDC_CREATURE_TYPE)), m_quantity_edit(get<Edit>(IDC_CREATURE_QUANTITY)),
		  m_quantity_spin(get<Spin>(IDC_CREATURE_QUANTITY_SPIN)),
		  m_custom_quantity_button(get<Button>(IDC_CREATURE_CUSTOM_QUANTITY)),
		  m_backpack_dialog(stack.get_artifacts(), IDD_ARTIFACT_BACKPACK)
	{
		translate_dialog(*this);
		onClick(IDC_CREATURE_CUSTOM_QUANTITY, &t_creature_stack_properties_dialog::on_custom_quantity_clicked);
		onFocusLost(IDC_CREATURE_QUANTITY, &t_creature_stack_properties_dialog::on_quantity_kill_focus);
	}

	void t_creature_stack_properties_dialog::onInit()
	{
		m_modified = false;
		m_has_custom_quantity = m_stack.get_quantity() > 0;
		for (t_creature_type type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
		{
			if (get_traits(type).expansion <= get_installed_expansion())
				insert_item(m_type_box, get_traits(type).name, type);
		}
		i32 index = find_item(m_type_box, m_stack.get_creature_type());
		if (index == -1)
			index = 0;
		m_type_box.select(index);
		m_quantity_edit.setLimit(k_quantity_digits);
		m_quantity_spin.setRange(1, k_maximum_quantity);
		m_custom_quantity_button.setCheck(m_has_custom_quantity);
		if (m_has_custom_quantity)
			set_window_int(m_quantity_edit, m_stack.get_quantity());
		else
			disable_quantity();
		create_backpack_dialog();
	}

	void t_creature_stack_properties_dialog::onOK()
	{
		Dialog::onOK();

		t_creature_type type = static_cast<t_creature_type>(m_type_box.itemData(m_type_box.selected()));
		i32             quantity;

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
		m_modified = m_modified || m_backpack_dialog.is_modified() || type != m_stack.get_creature_type()
		            || quantity != m_stack.get_quantity();
		if (m_backpack_dialog.is_modified())
			m_stack.set_artifacts(m_backpack_dialog.artifacts());
		m_stack.set_creature_type(type);
		m_stack.set_quantity(quantity);
	}

	void t_creature_stack_properties_dialog::on_custom_quantity_clicked()
	{
		m_has_custom_quantity = !m_has_custom_quantity;
		m_custom_quantity_button.setCheck(m_has_custom_quantity);
		if (m_has_custom_quantity)
		{
			set_window_int(m_quantity_edit, 1);
			m_quantity_edit.enable();
			m_quantity_spin.enable();
			m_quantity_edit.focus();
		}
		else
			disable_quantity();
	}

	// Only write the quantity back if the player needs to see a correction.
	void t_creature_stack_properties_dialog::on_quantity_kill_focus()
	{
		limit_window_int(m_quantity_edit, 1, k_maximum_quantity);
	}

	void t_creature_stack_properties_dialog::create_backpack_dialog()
	{
		place_panel(*this, IDC_PANE, m_backpack_dialog);
	}

	void t_creature_stack_properties_dialog::disable_quantity()
	{
		m_quantity_spin.enable(false);
		m_quantity_edit.enable(false);
		m_quantity_edit.setText("");
	}
}

std::unique_ptr<t_editor_creature_stack> editor::create_creature_stack()
{
	auto                               stack = std::make_unique<t_editor_creature_stack>();
	t_creature_stack_properties_dialog dialog(*stack);

	if (dialog.run() != IDOK)
		return nullptr;
	return stack;
}

bool editor::edit_creature_stack(t_editor_creature_stack& stack)
{
	t_creature_stack_properties_dialog dialog(stack);

	return dialog.run() == IDOK && dialog.is_modified();
}
