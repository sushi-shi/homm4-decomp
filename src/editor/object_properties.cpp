#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "campaign_editor_strings.h"
#include "edit_adv_object_context.h"
#include "editor_adv_spell_artifact.h"
#include "editor_army.h"
#include "editor_layout.h"
#include "editor_obelisk.h"
#include "editor_outpost.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"
#include "editor_prison.h"
#include "editor_sign.h"
#include "events.h"
#include "inventory.h"
#include "obelisk_color_names.h"
#include "replace_keywords.h"
#include "town_properties.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		class t_army_page : public Page
		{
		public:
			t_army_page(t_editor_army& army, t_edit_adv_object_context const& context)
				: Page(IDD_ARMY_PROPERTIES), m_army(army), m_troops(IDD_ARMY_TROOPS, &army.get_troops(), context), m_patrol(army)
			{
				translate_dialog(*this);
				control(IDC_OWNER).enable(context.has_players());
			}

			void onInit() override
			{
				fill_owners(get<Combo>(IDC_OWNER), m_army.get_owner());
				auto& boats = get<Combo>(IDC_SHIP_ALIGNMENT);

				boats.setItemData(boats.add(k_none_str), k_town_none);
				for (i32 i = 0; i < k_town_type_count; ++i)
					boats.setItemData(boats.add(get_alignment_name(t_town_type(i))), i);
				boats.select(boats.itemWith(m_army.get_boat_type()));
				get<Button>(IDC_GIVE_STARTING_TROOPS).setCheck(m_army.get_add_start_creatures());
				place_panel(*this, IDC_PANE, m_troops);
				place_panel(*this, IDC_ARMY_PATROL_INFO_PANE, m_patrol);
			}

			bool onApply() override
			{
				if (!m_troops.troops.is_empty() || boat_type() != k_town_none)
					return true;
				static_cast<Sheet*>(parent())->setActivePage(*this);
				messageBox("An army needs troops or a ship.", text(), Buttons::OK, Sign::Warning);
				return false;
			}

			bool apply()
			{
				auto owner = selected_owner(*this);
				bool give = get<Button>(IDC_GIVE_STARTING_TROOPS).check() != 0;
				bool changed = m_patrol.apply();

				if (!(m_troops.troops == m_army.get_troops()))
				{
					m_army.set_troops(m_troops.troops, boat_type());
					changed = true;
				}
				else if (boat_type() != m_army.get_boat_type())
				{
					m_army.set_boat_type(boat_type());
					changed = true;
				}
				if (owner != m_army.get_owner())
				{
					m_army.set_owner(owner);
					changed = true;
				}
				if (give != m_army.get_add_start_creatures())
				{
					m_army.set_add_start_creatures(give);
					changed = true;
				}
				return changed;
			}

		private:
			t_editor_army& m_army;
			t_troops m_troops;
			t_patrol m_patrol;

			t_town_type boat_type() const { return t_town_type(get<Combo>(IDC_SHIP_ALIGNMENT).selectedData(k_town_none)); }
		};

		class t_garrison_page : public Page
		{
		public:
			t_garrison_page(t_editor_garrisoned_adv_object& object, t_editor_ownable_garrisoned_adv_object* owned,
			                t_edit_adv_object_context const& context)
				: Page(owned ? IDD_OWNABLE_GARRISON_PROPERTIES : IDD_GARRISON_PROPERTIES), m_object(object),
				  m_ownable(owned), m_troops(IDD_GARRISON_TROOPS, object.has_garrison() ? &object.get_garrison() : nullptr, context)
			{
				translate_dialog(*this);
				onClick(IDC_CUSTOM_GARRISON, &t_garrison_page::update);
				if (owned)
					onSelect(IDC_OWNER, &t_garrison_page::update);
			}

			void onInit() override
			{
				if (m_ownable)
				{
					fill_owners(get<Combo>(IDC_OWNER), m_ownable->get_owner());
					get<Button>(IDC_CAN_REMOVE_GARRISON).setCheck(m_ownable->can_remove_garrison());
				}
				place_panel(*this, IDC_PANE, m_troops);
				get<Button>(IDC_CUSTOM_GARRISON).setCheck(m_object.has_garrison());
				update();
			}

			bool apply()
			{
				bool custom = get<Button>(IDC_CUSTOM_GARRISON).check() != 0;
				bool changed = custom != m_object.has_garrison();

				if (custom && (changed || !(m_troops.troops == m_object.get_garrison())))
				{
					m_object.set_garrison(m_troops.troops);
					changed = true;
				}
				else if (!custom && changed)
					m_object.remove_garrison();
				if (m_ownable)
				{
					auto owner = selected_owner(*this);
					bool removable = get<Button>(IDC_CAN_REMOVE_GARRISON).check() != 0;

					if (owner != m_ownable->get_owner())
					{
						m_ownable->set_owner(owner);
						changed = true;
					}
					if (owner != k_player_gray && removable != m_ownable->can_remove_garrison())
					{
						m_ownable->set_can_remove_garrison(removable);
						changed = true;
					}
				}
				return changed;
			}

		private:
			t_editor_garrisoned_adv_object& m_object;
			t_editor_ownable_garrisoned_adv_object* m_ownable;
			t_troops m_troops;

			void update()
			{
				m_troops.enable(get<Button>(IDC_CUSTOM_GARRISON).check() != 0);
				if (m_ownable)
					control(IDC_CAN_REMOVE_GARRISON).enable(selected_owner(*this) != k_player_gray);
			}
		};
	}

	bool edit(t_editor_army& army, t_edit_adv_object_context const& context)
	{
		t_army_page general(army, context);
		auto events = events_page(army, context);
		t_ai_page ai(army.get_ai_importance());
		Sheet sheet(k_army_properties_str);

		sheet.addPage(general);
		if (events)
			sheet.addPage(*events);
		sheet.addPage(ai);
		if (sheet.run() != IDOK)
			return false;
		bool changed = general.apply() || (events && events->changed());

		if (ai.importance != army.get_ai_importance())
		{
			army.set_ai_importance(ai.importance);
			changed = true;
		}
		return changed;
	}

	namespace
	{
		bool edit_garrison(t_editor_garrisoned_adv_object& object, t_editor_ownable_garrisoned_adv_object* owned,
		                   t_edit_adv_object_context const& context)
		{
			t_garrison_page general(object, owned, context);
			auto events = events_page(object, context);
			Sheet sheet(properties_title(object));

			sheet.addPage(general);
			if (events)
				sheet.addPage(*events);
			if (sheet.run() != IDOK)
				return false;
			bool changed = general.apply();

			return changed || (events && events->changed());
		}
	}

	bool edit(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
	{
		return edit_garrison(object, nullptr, context);
	}

	bool edit(t_editor_ownable_garrisoned_adv_object& object, t_edit_adv_object_context const& context)
	{
		return edit_garrison(object, &object, context);
	}

	bool edit(t_editor_obelisk& obelisk, t_edit_adv_object_context const&)
	{
		messageBox(replace_keywords(k_obelisk_object_message_str, "%color_name", *k_obelisk_color_names[obelisk.get_color()]),
		           replace_keywords(k_obelisk_object_message_title_str, "%type_name", obelisk.get_name()));
		return false;
	}

	bool edit(t_editor_outpost& outpost, t_edit_adv_object_context const& context)
	{
		t_owner_pane owner(outpost, context);
		Dialog dialog(IDD_OWNABLE_PROPERTIES);

		translate_dialog(dialog);
		dialog.setText(replace_keywords(dialog.text(), "%type_name", outpost.get_name()));
		place_panel(dialog, IDC_PANE, owner);
		return dialog.run() == IDOK && owner.apply();
	}

	bool edit(t_editor_ownable_scriptable_stationary_adv_object& object, t_edit_adv_object_context const& context)
	{
		t_owner_pane owner(object, context);
		auto events = events_page(object, context);
		Page general(IDD_OWNABLE_SCRIPTABLE_GENERAL);
		Sheet sheet(properties_title(object));

		translate_dialog(general);
		place_panel(general, IDC_PANE, owner);
		sheet.addPage(general);
		if (events)
			sheet.addPage(*events);
		if (sheet.run() != IDOK)
			return false;
		bool changed = owner.apply();

		return changed || (events && events->changed());
	}

	bool edit(t_editor_prison& prison, t_edit_adv_object_context const& context)
	{
		t_editor_hero hero = prison.get_hero();

		if (!edit_hero(hero, context, k_prison_property_title))
			return false;
		prison.get_hero() = hero;
		return true;
	}

	bool edit(t_editor_sign& sign, t_edit_adv_object_context const&)
	{
		Dialog dialog(IDD_SIGN_PROPERTIES);
		auto text = sign.get_text();

		translate_dialog(dialog);
		dialog.setText(replace_keywords(dialog.text(), "%type_name", sign.get_name()));
		dialog.bindText(IDC_MESSAGE, text);
		if (dialog.run() != IDOK)
			return false;
		std::erase(text, '\r');
		if (text == sign.get_text())
			return false;
		sign.set_text(text);
		return true;
	}

	bool edit(t_editor_adv_spell_artifact& scroll, t_edit_adv_object_context const&)
	{
		auto spell = scroll.get_spell();

		if (!choose_spell(spell) || scroll.get_spell() == spell)
			return false;
		scroll.set_spell(spell);
		return true;
	}
}
