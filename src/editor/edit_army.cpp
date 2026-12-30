#include "precompiled.h"

#include "edit_object.h"

#include <memory>

#include "campaign_editor_strings.h"
#include "control_items.h"
#include "edit_adv_object_context.h"
#include "editor_army.h"
#include "editor_army_troops.h"
#include "editor_layout.h"
#include "editor_player_name.h"
#include "enum_operators.h"
#include "events.h"
#include "inventory.h"
#include "town_properties.h"
#include "town_type.h"

namespace
{
	using namespace dialogs;
	using namespace editor;

	// An army without a stack needs a ship.
	class t_general_page_parent_sheet
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;

	protected:
		~t_general_page_parent_sheet() = default;
	};

	i32 get_stack_count(t_editor_army_troops const& troops)
	{
		i32 count = 0;

		for (i32 slot = 0; slot < t_editor_army_troops::k_stack_count; slot++)
			if (troops.get_stack(slot))
				count++;
		return count;
	}

	class t_general_page : public Page
	{
	public:
		t_general_page(t_general_page_parent_sheet& parent_sheet, t_editor_army& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_modified; }

		void on_troops_changed(t_editor_army_troops const& troops);

	protected:
		void onInit() override;
		void onOK() override;
		void on_ship_alignment_changed();

	private:
		void init_patrol_info_pane();
		void init_troops_dialog();
		void init_ship_alignment_box();
		void init_owner_box();

		t_general_page_parent_sheet&     m_parent_sheet;
		t_editor_army&                   m_object;
		t_edit_adv_object_context const& m_context;
		bool                             m_modified;
		Button&                          m_add_start_creatures_button;
		Combo&                           m_owner_box;
		t_town_type                      m_boat_type; // k_town_none on land
		Combo&                           m_ship_alignment_box;
		i32                              m_stack_count;
		t_troops                         m_troops_dialog;
		t_patrol                         m_patrol_info_pane;
	};

	t_general_page::t_general_page(t_general_page_parent_sheet& parent_sheet, t_editor_army& object,
	                               t_edit_adv_object_context const& context)
		: Page(IDD_ARMY_PROPERTIES), m_parent_sheet(parent_sheet), m_object(object), m_context(context), m_modified(false),
		  m_add_start_creatures_button(get<Button>(IDC_GIVE_STARTING_TROOPS)), m_owner_box(get<Combo>(IDC_OWNER)),
		  m_boat_type(object.get_boat_type()), m_ship_alignment_box(get<Combo>(IDC_SHIP_ALIGNMENT)), m_stack_count(0),
		  m_troops_dialog(IDD_ARMY_TROOPS, &object.get_troops(), context), m_patrol_info_pane(object)
	{
		translate_dialog(*this);
		onSelect(IDC_SHIP_ALIGNMENT, &t_general_page::on_ship_alignment_changed);
	}

	// Retail bug: on opening the page, an empty stack list disables OK even on a ship. Changing to a ship with the same empty
	// list enables OK.
	void t_general_page::onInit()
	{
		m_modified = false;
		m_stack_count = get_stack_count(m_object.get_troops());
		m_boat_type = m_object.get_boat_type();
		init_owner_box();
		init_ship_alignment_box();
		init_troops_dialog();
		init_patrol_info_pane();
		if (m_stack_count <= 0)
			m_parent_sheet.disable_ok_button();
		m_add_start_creatures_button.setCheck(m_object.get_add_start_creatures());
	}

	void t_general_page::onOK()
	{
		t_editor_army_troops const& troops = m_object.get_troops();

		if (!(m_troops_dialog.troops == troops))
		{
			m_modified = true;
			m_object.set_troops(m_troops_dialog.troops, m_boat_type);
		}
		else if (m_boat_type != m_object.get_boat_type())
		{
			m_modified = true;
			m_object.set_boat_type(m_boat_type);
		}

		t_player_color owner = static_cast<t_player_color>(m_owner_box.itemData(m_owner_box.selected()));

		if (owner != m_object.get_owner())
		{
			m_modified = true;
			m_object.set_owner(owner);
		}
		m_modified = m_patrol_info_pane.apply() || m_modified;

		bool add_start_creatures = m_add_start_creatures_button.check() != 0;

		if (add_start_creatures != m_object.get_add_start_creatures())
		{
			m_modified = true;
			m_object.set_add_start_creatures(add_start_creatures);
		}
	}

	void t_general_page::on_ship_alignment_changed()
	{
		t_town_type boat_type = static_cast<t_town_type>(m_ship_alignment_box.itemData(m_ship_alignment_box.selected()));
		bool        had_boat = m_boat_type != k_town_none;

		m_boat_type = boat_type;
		if (m_stack_count == 0)
		{
			if (boat_type != k_town_none)
			{
				if (!had_boat)
					m_parent_sheet.enable_ok_button();
			}
			else if (had_boat)
				m_parent_sheet.disable_ok_button();
		}
	}

	void t_general_page::on_troops_changed(t_editor_army_troops const& troops)
	{
		bool was_empty = m_stack_count == 0;

		m_stack_count = get_stack_count(troops);
		if (m_boat_type == k_town_none)
		{
			if (m_stack_count == 0)
			{
				if (!was_empty)
					m_parent_sheet.disable_ok_button();
			}
			else if (was_empty)
				m_parent_sheet.enable_ok_button();
		}
	}

	void t_general_page::init_owner_box()
	{
		insert_item(m_owner_box, get_editor_player_name(k_player_gray), k_player_gray);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_object.get_owner());
		m_owner_box.enable(m_context.has_players());
	}

	void t_general_page::init_patrol_info_pane()
	{
		place_panel(*this, IDC_ARMY_PATROL_INFO_PANE, m_patrol_info_pane);
	}

	void t_general_page::init_ship_alignment_box()
	{
		insert_item(m_ship_alignment_box, k_none_str, k_town_none);
		for (t_town_type type = k_town_life; type < k_town_type_count; enum_incr(type))
			insert_item(m_ship_alignment_box, get_alignment_name(type), type);
		select_item(m_ship_alignment_box, m_boat_type);
	}

	void t_general_page::init_troops_dialog()
	{
		m_troops_dialog.on_troops_changed = [this](t_editor_army_troops const& troops) { on_troops_changed(troops); };
		place_panel(*this, IDC_PANE, m_troops_dialog);
	}

	class t_army_properties_sheet : public Sheet, private t_general_page_parent_sheet
	{
	public:
		t_army_properties_sheet(t_editor_army& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_general_page.is_modified() || m_ai_data_modified || m_events_page->changed(); }

		void onInit() override;
		void onOK() override;
		void disable_ok_button() override;
		void enable_ok_button() override;

	private:
		t_editor_army&                 m_object;
		t_general_page                 m_general_page;
		std::unique_ptr<t_object_page> m_events_page;
		t_ai_page                      m_ai_data_page;
		bool                           m_ai_data_modified;
		i32                            m_ok_button_disable_count;
		Button*                        m_ok_button; // nullptr until the sheet is made
	};

	t_army_properties_sheet::t_army_properties_sheet(t_editor_army& object, t_edit_adv_object_context const& context)
		: Sheet(k_army_properties_str), m_object(object), m_general_page(*this, object, context),
		  m_events_page(events_page(object, context)), m_ai_data_page(object.get_ai_importance()), m_ai_data_modified(false),
		  m_ok_button_disable_count(0), m_ok_button(nullptr)
	{
		addPage(m_general_page);
		addPage(*m_events_page);
		addPage(m_ai_data_page);
	}

	// The first page is made in here, before the sheet has its button and begins to count. What the page asks for then is
	// forgotten, so that an empty ship is accepted as it is. No army has neither a stack nor a ship.
	void t_army_properties_sheet::onInit()
	{
		Sheet::onInit();
		m_ok_button = &get<Button>(IDOK);
		m_ok_button_disable_count = 0;
	}

	void t_army_properties_sheet::onOK()
	{
		Sheet::onOK();
		m_ai_data_modified = m_ai_data_page.importance != m_object.get_ai_importance();
		m_object.set_ai_importance(m_ai_data_page.importance);
	}

	void t_army_properties_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0 && m_ok_button)
			m_ok_button->enable(false);
	}

	void t_army_properties_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0 && m_ok_button)
			m_ok_button->enable();
	}
}

bool editor::edit(t_editor_army& object, t_edit_adv_object_context const& context)
{
	t_army_properties_sheet sheet(object, context);

	return sheet.run() == IDOK && sheet.is_modified();
}
