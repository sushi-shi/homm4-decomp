#include "precompiled.h"

#include "properties.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

#include "campaign_editor_strings.h"
#include "document.h"
#include "editor_adv_spell_artifact.h"
#include "editor_army.h"
#include "editor_layout.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"
#include "editor_player_name.h"
#include "editor_sign.h"
#include "editor_town.h"
#include "inventory.h"
#include "objects.h"
#include "replace_keywords.h"
#include "town_properties.h"

namespace editor
{
	void fill_owners(dialogs::Combo& choices, t_player_color owner)
	{
		choices.setItemData(choices.add(get_editor_player_name(k_player_gray)), k_player_gray);
		for (i32 i = 0; i < k_max_players; ++i)
			choices.setItemData(choices.add(get_editor_player_name(t_player_color(i))), i);
		choices.select(choices.itemWith(owner));
	}

	t_player_color selected_owner(dialogs::Dialog& dialog)
	{
		return t_player_color(dialog.get<dialogs::Combo>(IDC_OWNER).selectedData(k_player_gray));
	}

	namespace
	{
		using namespace dialogs;

		class t_army_page : public Page
		{
		public:
			explicit t_army_page(t_editor_army& army)
				: Page(IDD_ARMY_PROPERTIES), m_army(army), m_troops(IDD_ARMY_TROOPS, &army.get_troops()), m_patrol(army)
			{
				translate_dialog(*this);
			}

			void onInit() override
			{
				fill_owners(get<Combo>(IDC_OWNER), m_army.get_owner());
				auto& boats = get<Combo>(IDC_SHIP_ALIGNMENT);

				boats.setItemData(boats.add(k_none_str), k_town_none);
				for (i32 i = 0; i < k_town_type_count; ++i)
					boats.setItemData(boats.add(get_town_type_name(t_town_type(i))), i);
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
			t_garrison_page(t_editor_garrisoned_adv_object& object, t_editor_ownable_garrisoned_adv_object* owned)
				: Page(owned ? IDD_OWNABLE_GARRISON_PROPERTIES : IDD_GARRISON_PROPERTIES), m_object(object),
				  m_ownable(owned), m_troops(IDD_GARRISON_TROOPS, object.has_garrison() ? &object.get_garrison() : nullptr)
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

		class t_owner_pane : public Dialog
		{
		public:
			explicit t_owner_pane(t_editor_ownable_adv_object& object)
				: Dialog(IDD_OWNABLE_OWNER), m_object(object)
			{
			}

			void onInit() override
			{
				for (i32 i = 0; i < k_max_players; ++i)
					control(IDC_OWNER_RED + i).setText(get_player_color_name(t_player_color(i)));
				auto owner = m_object.get_owner();

				setRadio(IDC_OWNER_NO_PLAYER, owner == k_player_gray ? 0 : owner + 1);
			}

			bool apply()
			{
				i32 button = radio(IDC_OWNER_NO_PLAYER);
				auto owner = button == 0 ? k_player_gray : t_player_color(button - 1);

				if (owner == m_object.get_owner())
					return false;
				m_object.set_owner(owner);
				return true;
			}

		private:
			t_editor_ownable_adv_object& m_object;
		};

		bool edit_properties(t_editor_adv_object& object)
		{
			if (auto* town = dynamic_cast<t_editor_town_base*>(&object))
				return edit_town(*town);
			if (auto* army = dynamic_cast<t_editor_army*>(&object))
			{
				t_army_page general(*army);
				t_ai_page ai(army->get_ai_importance());
				Sheet sheet(object.get_name());

				sheet.addPage(general);
				sheet.addPage(ai);
				if (sheet.run() != IDOK)
					return false;
				bool changed = general.apply();

				if (ai.importance != army->get_ai_importance())
				{
					army->set_ai_importance(ai.importance);
					changed = true;
				}
				return changed;
			}
			if (auto* fort = dynamic_cast<t_editor_garrisoned_adv_object*>(&object))
			{
				t_garrison_page general(*fort, dynamic_cast<t_editor_ownable_garrisoned_adv_object*>(fort));
				Sheet sheet(object.get_name());

				sheet.addPage(general);
				return sheet.run() == IDOK && general.apply();
			}
			if (auto* sign = dynamic_cast<t_editor_sign*>(&object))
			{
				Dialog dialog(IDD_SIGN_PROPERTIES);
				auto text = sign->get_text();

				translate_dialog(dialog);
				dialog.bindText(IDC_MESSAGE, text);
				if (dialog.run() != IDOK)
					return false;
				std::erase(text, '\r');
				if (text == sign->get_text())
					return false;
				sign->set_text(text);
				return true;
			}
			if (auto* scroll = dynamic_cast<t_editor_adv_spell_artifact*>(&object))
			{
				auto spell = scroll->get_spell();

				if (!choose_spell(spell) || scroll->get_spell() == spell)
					return false;
				scroll->set_spell(spell);
				return true;
			}
			if (auto* owned = dynamic_cast<t_editor_ownable_adv_object*>(&object))
			{
				t_owner_pane owner(*owned);

				if (dynamic_cast<t_editor_ownable_scriptable_stationary_adv_object*>(owned))
				{
					Page page(IDD_OWNABLE_SCRIPTABLE_GENERAL);
					Sheet sheet(object.get_name());

					translate_dialog(page);
					place_panel(page, IDC_PANE, owner);
					sheet.addPage(page);
					return sheet.run() == IDOK && owner.apply();
				}
				Dialog dialog(IDD_OWNABLE_PROPERTIES);

				translate_dialog(dialog);
				place_panel(dialog, IDC_PANE, owner);
				return dialog.run() == IDOK && owner.apply();
			}
			messageBox(k_cant_edit_object_str, object.get_name(), Buttons::OK, Sign::Information);
			return false;
		}
	}

	void edit_object_properties(t_document& document, i32 id)
	{
		auto copy = copy_object(std::as_const(document.map()).get_editor_object(id));

		if (edit_properties(*copy))
			replace_object(document, id, std::move(copy));
	}
}
