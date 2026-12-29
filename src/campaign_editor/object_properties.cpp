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
	namespace
	{
		using namespace dialogs;

		void fill_owners(Combo& choices, t_player_color owner)
		{
			choices.setItemData(choices.add(get_editor_player_name(k_player_gray)), k_player_gray);
			for (i32 i = 0; i < k_max_players; ++i)
				choices.setItemData(choices.add(get_editor_player_name(t_player_color(i))), i);
			choices.select(choices.itemWith(owner));
		}

		t_player_color selected_owner(Dialog& dialog)
		{
			return t_player_color(dialog.get<Combo>(IDC_OWNER).selectedData(k_player_gray));
		}

		class t_ai_page : public Page
		{
		public:
			explicit t_ai_page(t_ai_importance current)
				: Page(IDD_AI_DATA_PROPERTY_PAGE), importance(current)
			{
				translate_dialog(*this);
			}

			void onInit() override
			{
				auto& choice = get<Combo>(IDC_AI_IMPORTANCE);

				choice.add(k_ai_importance_normal_str);
				choice.add(k_ai_importance_high_str);
				choice.add(k_ai_importance_vital_str);
				choice.select(importance);
			}

			void onOK() override
			{
				importance = t_ai_importance(get<Combo>(IDC_AI_IMPORTANCE).selected());
			}

			t_ai_importance importance;
		};

		class t_town_page : public Page
		{
		public:
			explicit t_town_page(t_editor_town_base& town)
				: Page(IDD_TOWN_PROPERTIES), m_town(town), m_troops(IDD_TOWN_TROOPS, town.get_garrison()),
				  m_name(town.get_given_name())
			{
				translate_dialog(*this);
				onClick(IDC_CUSTOM_TOWN_NAME, &t_town_page::toggle_name);
				onClick(IDC_CUSTOM_TOWN_GARRISON, &t_town_page::update_garrison);
				onClick(IDC_LINK_TOWN_TO_PLAYER, &t_town_page::update_link);
			}

			void onInit() override
			{
				fill_owners(get<Combo>(IDC_OWNER), m_town.get_owner());
				if (auto* town = dynamic_cast<t_editor_town*>(&m_town))
				{
					auto type = town->get_type();

					control(IDC_ALIGNMENT).setText(replace_keywords(k_town_alignment_fmt_str, "%alignment",
					                                get_alignment_name(type), "%town_type", get_town_type_name(type)));
					control(IDC_LINK_TOWN_TO_PLAYER).show(false);
					control(IDC_LINK_PLAYER_COLOR).show(false);
				}
				else if (auto* random = dynamic_cast<t_editor_random_town*>(&m_town))
				{
					control(IDC_ALIGNMENT).setText(k_unknown_str);
					auto& players = get<Combo>(IDC_LINK_PLAYER_COLOR);

					for (i32 i = 0; i < k_max_players; ++i)
						players.setItemData(players.add(get_player_color_name(t_player_color(i))), i);
					players.select(std::max(0, players.itemWith(random->get_linked_player())));
					get<Button>(IDC_LINK_TOWN_TO_PLAYER).setCheck(random->get_link_type() == k_link_player);
					update_link();
				}
				get<Button>(IDC_CUSTOM_TOWN_NAME).setCheck(!m_name.empty());
				show_name();
				place_panel(*this, IDC_PANE, m_troops);
				get<Button>(IDC_CUSTOM_TOWN_GARRISON).setCheck(m_town.get_garrison() != nullptr);
				update_garrison();
			}

			bool onApply() override
			{
				if (!get<Button>(IDC_CUSTOM_TOWN_NAME).check() || !control(IDC_NAME).text().empty())
					return true;
				static_cast<Sheet*>(parent())->setActivePage(*this);
				messageBox("Enter a town name.", text(), Buttons::OK, Sign::Warning);
				control(IDC_NAME).focus();
				return false;
			}

			bool apply()
			{
				std::string name = get<Button>(IDC_CUSTOM_TOWN_NAME).check() ? control(IDC_NAME).text() : "";
				auto owner = selected_owner(*this);
				bool changed = owner != m_town.get_owner() || name != m_town.get_given_name();

				m_town.set_owner(owner);
				m_town.set_given_name(name);
				if (get<Button>(IDC_CUSTOM_TOWN_GARRISON).check())
				{
					if (!m_town.get_garrison() || !(m_troops.troops == *m_town.get_garrison()))
					{
						m_town.set_garrison(std::make_unique<t_editor_army_troops>(m_troops.troops));
						changed = true;
					}
				}
				else if (m_town.get_garrison())
				{
					m_town.set_garrison(nullptr);
					changed = true;
				}
				if (auto* random = dynamic_cast<t_editor_random_town*>(&m_town))
				{
					if (get<Button>(IDC_LINK_TOWN_TO_PLAYER).check())
					{
						auto player = t_player_color(get<Combo>(IDC_LINK_PLAYER_COLOR).selectedData(k_player_red));

						changed |= random->get_link_type() != k_link_player || random->get_linked_player() != player;
						random->set_linked_player(player);
					}
					else if (random->get_link_type() != k_link_none)
					{
						random->set_link_type(k_link_none);
						changed = true;
					}
				}
				return changed;
			}

		private:
			t_editor_town_base& m_town;
			t_troops m_troops;
			std::string m_name;

			void show_name()
			{
				bool custom = get<Button>(IDC_CUSTOM_TOWN_NAME).check() != 0;

				control(IDC_NAME).enable(custom);
				control(IDC_NAME).setText(custom ? m_name : k_unknown_str.get());
			}

			void toggle_name()
			{
				if (!get<Button>(IDC_CUSTOM_TOWN_NAME).check())
					m_name = control(IDC_NAME).text();
				show_name();
				if (get<Button>(IDC_CUSTOM_TOWN_NAME).check())
					control(IDC_NAME).focus();
			}

			void update_garrison() { m_troops.enable(get<Button>(IDC_CUSTOM_TOWN_GARRISON).check() != 0); }
			void update_link() { control(IDC_LINK_PLAYER_COLOR).enable(get<Button>(IDC_LINK_TOWN_TO_PLAYER).check() != 0); }
		};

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
				auto& boats = get<Combo>(IDC_BOAT_TYPE);

				boats.setItemData(boats.add(k_none_str), k_town_none);
				for (i32 i = 0; i < k_town_type_count; ++i)
					boats.setItemData(boats.add(get_town_type_name(t_town_type(i))), i);
				boats.select(boats.itemWith(m_army.get_boat_type()));
				get<Button>(IDC_ADD_START_CREATURES).setCheck(m_army.get_add_start_creatures());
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
				bool give = get<Button>(IDC_ADD_START_CREATURES).check() != 0;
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

			t_town_type boat_type() const { return t_town_type(get<Combo>(IDC_BOAT_TYPE).selectedData(k_town_none)); }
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
			{
				t_town_page general(*town);
				t_ai_page ai(town->get_ai_importance());
				Sheet sheet(object.get_name());

				sheet.addPage(general);
				sheet.addPage(ai);
				if (sheet.run() != IDOK)
					return false;
				bool changed = general.apply();

				if (ai.importance != town->get_ai_importance())
				{
					town->set_ai_importance(ai.importance);
					changed = true;
				}
				return changed;
			}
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
