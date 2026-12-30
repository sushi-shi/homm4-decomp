#include "precompiled.h"

#include "edit_object.h"

#include <memory>
#include <string>

#include "control_items.h"
#include "edit_adv_object_context.h"
#include "editor_carryover_hero.h"
#include "editor_layout.h"
#include "events.h"
#include "inventory.h"
#include "is_blank.h"

namespace
{
	using namespace dialogs;

	// The sheet cannot be closed with OK while a certain hero is asked for and has no name.
	class t_general_page_client
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;

	protected:
		~t_general_page_client() = default;
	};

	class t_general_page : public editor::t_object_page
	{
	public:
		t_general_page(t_general_page_client& client, t_editor_carryover_hero& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;
		void on_hero_name_edited();
		void on_hero_name_selected();
		void on_hero_type_clicked();

	private:
		void apply_owner();
		void init_hero_name_box();
		void init_hero_controls();
		void on_hero_name_changed(std::string const& name)
		{
			if (!is_blank(name))
			{
				if (!m_has_valid_name)
				{
					m_client.enable_ok_button();
					m_has_valid_name = true;
				}
			}
			else if (m_has_valid_name)
			{
				m_client.disable_ok_button();
				m_has_valid_name = false;
			}
		}

		t_general_page_client& m_client;
		t_editor_carryover_hero& m_object;
		t_edit_adv_object_context const& m_context;
		bool m_specific_hero = false; // false: the most powerful one that is left
		bool m_has_valid_name = true;
		Combo& m_owner_box;
		Button& m_any_hero_button;
		Button& m_specific_hero_button;
		Combo& m_hero_name_box;
		editor::t_patrol m_patrol_info_pane;
	};

	t_general_page::t_general_page(t_general_page_client& client, t_editor_carryover_hero& object,
	                               t_edit_adv_object_context const& context)
		: t_object_page(IDD_CARRYOVER_HERO_PROPERTIES), m_client(client), m_object(object), m_context(context),
		  m_owner_box(get<Combo>(IDC_OWNER)), m_any_hero_button(get<Button>(IDC_ANY_HERO)),
		  m_specific_hero_button(get<Button>(IDC_SPECIFIC_HERO)), m_hero_name_box(get<Combo>(IDC_HERO_NAME)),
		  m_patrol_info_pane(object)
	{
		editor::translate_dialog(*this);
		onChange(IDC_HERO_NAME, &t_general_page::on_hero_name_edited);
		onSelect(IDC_HERO_NAME, &t_general_page::on_hero_name_selected);
		onClick(IDC_ANY_HERO, &t_general_page::on_hero_type_clicked);
		onClick(IDC_SPECIFIC_HERO, &t_general_page::on_hero_type_clicked);
	}

	void t_general_page::onInit()
	{
		m_has_valid_name = true;
		m_specific_hero = !m_object.get_hero_name().empty();
		Page::onInit();
		editor::fill_owners(m_owner_box, m_object.get_owner());
		m_owner_box.enable(m_context.has_players());
		init_hero_controls();
		editor::place_panel(*this, IDC_PATROL_INFO_PANE, m_patrol_info_pane);
	}

	void t_general_page::init_hero_controls()
	{
		(m_specific_hero ? m_specific_hero_button : m_any_hero_button).setCheck(1);
		init_hero_name_box();
		if (m_specific_hero)
			m_hero_name_box.setText(m_object.get_hero_name());
		else
			m_hero_name_box.enable(false);
	}

	void t_general_page::init_hero_name_box()
	{
		t_editor_name_set const& names = m_context.get_campaign_hero_names();
		t_editor_name_set::const_iterator const end = names.end();

		for (t_editor_name_set::const_iterator name = names.begin(); name != end; ++name)
			editor::insert_item(m_hero_name_box, *name, 0);
	}

	void t_general_page::onOK()
	{
		Page::onOK();
		apply_owner();

		std::string hero_name;

		if (m_specific_hero)
			hero_name = m_hero_name_box.text();
		if (hero_name != m_object.get_hero_name())
		{
			m_changed = true;
			m_object.set_hero_name(hero_name);
		}
		if (m_patrol_info_pane.apply())
			m_changed = true;
	}

	void t_general_page::apply_owner()
	{
		t_player_color owner = static_cast<t_player_color>(m_owner_box.itemData(m_owner_box.selected()));

		if (owner != m_object.get_owner())
		{
			m_changed = true;
			m_object.set_owner(owner);
		}
	}

	void t_general_page::on_hero_name_edited()
	{
		on_hero_name_changed(m_hero_name_box.text());
	}

	void t_general_page::on_hero_name_selected()
	{
		i32 index = m_hero_name_box.selected();

		on_hero_name_changed(index >= 0 ? m_hero_name_box.itemText(index) : std::string());
	}

	void t_general_page::on_hero_type_clicked()
	{
		if (m_specific_hero_button.check())
		{
			if (!m_specific_hero)
			{
				m_hero_name_box.enable();
				m_has_valid_name = false;
				m_client.disable_ok_button();
				m_specific_hero = true;
			}
		}
		else if (m_specific_hero)
		{
			m_hero_name_box.setText("");
			m_hero_name_box.enable(false);
			if (!m_has_valid_name)
				m_client.enable_ok_button();
			m_specific_hero = false;
		}
	}

	class t_properties_sheet : public Sheet, private t_general_page_client
	{
	public:
		t_properties_sheet(t_editor_carryover_hero& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_general_page.changed() || (m_events_page && m_events_page->changed()); }

		void disable_ok_button() override;
		void enable_ok_button() override;

	private:
		t_general_page m_general_page;
		std::unique_ptr<editor::t_object_page> m_events_page;
		Button& m_ok_button;
		i32 m_ok_button_disable_count = 0;
	};

	t_properties_sheet::t_properties_sheet(t_editor_carryover_hero& object, t_edit_adv_object_context const& context)
		: Sheet(editor::properties_title(object)), m_general_page(*this, object, context),
		  m_events_page(editor::events_page(object, context)), m_ok_button(get<Button>(IDOK))
	{
		addPage(m_general_page);
		if (m_events_page)
			addPage(*m_events_page);
	}

	void t_properties_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button.enable(false);
	}

	void t_properties_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button.enable();
	}
}

bool editor::edit(t_editor_carryover_hero& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet sheet(object, context);

	return sheet.run() == IDOK && sheet.is_modified();
}
