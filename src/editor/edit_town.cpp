#include "precompiled.h"

#include "inventory.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "campaign_editor_strings.h"
#include "edit_adv_object_context.h"
#include "edit_object.h"
#include "editor_building_traits.h"
#include "editor_layout.h"
#include "editor_player_name.h"
#include "editor_town.h"
#include "events.h"
#include "random_town_building_traits.h"
#include "replace_keywords.h"
#include "skill_properties.h"
#include "spell_properties.h"
#include "town_properties.h"
#include "town_school_skills.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		class t_town_page : public Page
		{
		public:
			t_town_page(t_editor_town_base& town, t_edit_adv_object_context const& context)
				: Page(IDD_TOWN_PROPERTIES), m_town(town), m_troops(IDD_TOWN_TROOPS, town.get_garrison(), context),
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

		class t_buildings : public Page
		{
		public:
			t_buildings(t_editor_town_base& town, t_town_type type)
				: Page(IDD_TOWN_BUILDINGS), m_town(town), m_type(type), m_tree(get<Tree>(IDC_BUILDING_TREE))
			{
				translate_dialog(*this);
				onClick(IDC_CUSTOM_BUILDINGS, &t_buildings::choose_custom);
				onCheck(IDC_BUILDING_TREE, &t_buildings::change_building);
			}

			bool changed = false;

			void onInit() override
			{
				bool custom = m_town.get_buildings() != nullptr;

				add_buildings(k_building_none, nullptr);
				m_tree.enable(custom);
				get<Button>(IDC_CUSTOM_BUILDINGS).setCheck(custom);
				get<Button>(IDC_HAS_FORT).setCheck(!custom && m_town.get_fort());
				control(IDC_HAS_FORT).enable(!custom);
			}

			void onOK() override
			{
				using town = t_editor_town_base;
				auto old = m_town.get_buildings();

				if (get<Button>(IDC_CUSTOM_BUILDINGS).check())
				{
					auto states = std::make_unique<town::t_building_states>(town::k_building_not_built);

					for (auto* item : m_items)
						if (item)
							(*states)[item->data] = town::t_building_state(item->check);
					if (!old || *states != *old)
					{
						m_town.set_buildings(std::move(states));
						changed = true;
					}
				}
				else
				{
					if (old)
					{
						m_town.set_buildings(nullptr);
						changed = true;
					}
					bool fort = get<Button>(IDC_HAS_FORT).check() != 0;

					if (m_town.get_fort() != fort)
					{
						m_town.set_fort(fort);
						changed = true;
					}
				}
			}

		private:
			t_editor_town_base& m_town;
			t_town_type m_type;
			Tree& m_tree;
			std::array<Tree::Item*, k_town_building_count> m_items{};

			void add_buildings(t_town_building base, Tree::Item* parent)
			{
				bool random = m_type == k_town_none;

				for (i32 i = k_building_town_hall; i < k_town_building_count; ++i)
				{
					auto building = t_town_building(i);

					if (!(random ? random_town_has_building(building) : town_has_building(m_type, building)))
						continue;
					if ((random ? get_random_town_base_building(building) : get_base_building(m_type, building)) != base)
						continue;
					auto const& name = random ? get_random_town_building_name(building) : get_traits(m_type, building).name;
					auto* item = m_tree.add(parent, name, building);

					m_items[i] = item;
					if (auto states = m_town.get_buildings())
						item->check = (*states)[building];
					item->open = true;
					add_buildings(building, item);
				}
			}

			void choose_custom()
			{
				bool custom = get<Button>(IDC_CUSTOM_BUILDINGS).check() != 0;

				if (custom)
					get<Button>(IDC_HAS_FORT).setCheck(false);
				else
					for (auto* item : m_items)
						if (item)
							item->check = t_editor_town_base::k_building_not_built;
				m_tree.enable(custom);
				control(IDC_HAS_FORT).enable(!custom);
			}

			// A built upgrade needs all of its predecessors. Choosing one dwelling
			// can knock out an entire branch on the other side of the tree.
			void build(Tree::Item& item)
			{
				if (item.parent && item.parent->check != t_editor_town_base::k_building_built)
				{
					item.parent->check = t_editor_town_base::k_building_built;
					build(*item.parent);
				}
				auto building = t_town_building(item.data);
				auto other = m_type == k_town_none ? get_random_town_alternative_building(building)
				                                   : get_alternative_building(m_type, building);

				if (other != k_building_none && m_items[other])
					remove(*m_items[other]);
			}

			void remove(Tree::Item& item)
			{
				if (item.check != t_editor_town_base::k_building_built)
					return;
				item.check = t_editor_town_base::k_building_not_built;
				for (auto& child : item.children)
					remove(*child);
			}

			void change_building()
			{
				auto& item = *m_tree.selected();

				if (item.check == t_editor_town_base::k_building_built)
					build(item);
				else if (item.check == t_editor_town_base::k_building_disabled)
					for (auto& child : item.children)
						remove(*child);
			}
		};

		class t_school : public Page
		{
		public:
			t_school(t_editor_town_base& town, t_town_type type)
				: Page(IDD_TOWN_SKILLS), m_town(town), m_type(type), m_list(get<CheckList>(IDC_TOWN_SKILLS))
			{
				translate_dialog(*this, type == k_town_order ? "town_properties_skills_academy"
				                        : type == k_town_life ? "town_properties_skills_haven"
				                                              : "town_properties_skills_random");
				onCheck(IDC_TOWN_SKILLS, &t_school::update);
				onClick(IDC_CUSTOM_SKILLS, &t_school::update);
			}

			bool changed = false;

			void onInit() override
			{
				t_skill_set possible = m_type == k_town_none
				    ? t_skill_set(get_possible_town_school_skills(k_town_order) | get_possible_town_school_skills(k_town_life))
				    : get_possible_town_school_skills(m_type);

				m_list.setColumnWidth(m_list.rect().width / 2);
				for (i32 i = k_skill_tactics; i < k_skill_type_count; ++i)
				{
					if (!possible[i])
						continue;
					i32 row = m_list.add(get_name(t_skill_type(i)));

					m_list.setItemData(row, i);
					m_list.setCheck(row, m_town.get_required_skills()[i] ? k_required
					                     : m_town.get_allowed_skills()[i] ? k_possible : k_excluded);
				}
				get<Button>(IDC_CUSTOM_SKILLS).setCheck(m_town.has_custom_skills());
				update();
			}

			void onOK() override
			{
				bool custom = get<Button>(IDC_CUSTOM_SKILLS).check() != 0;
				t_skill_set allowed;
				t_skill_set required;

				for (i32 row = 0; row < m_list.count(); ++row)
				{
					auto skill = m_list.itemData(row);

					allowed[skill] = m_list.check(row) != k_excluded;
					required[skill] = m_list.check(row) == k_required;
				}

				changed = custom != m_town.has_custom_skills() ||
				          (custom && (allowed != m_town.get_allowed_skills() || required != m_town.get_required_skills()));
				m_town.set_custom_skills(custom);
				m_town.set_allowed_skills(allowed);
				m_town.set_required_skills(required);
			}

		private:
			enum { k_possible, k_required, k_excluded };
			t_editor_town_base& m_town;
			t_town_type m_type;
			CheckList& m_list;

			// A random town must be playable as either kind of school. Skills they
			// share count towards both sets of four, even before the town is chosen.
			void update()
			{
				m_list.enable(get<Button>(IDC_CUSTOM_SKILLS).check() != 0);
				for (i32 row = 0; row < m_list.count(); ++row)
					m_list.enableItem(row, true);
				for (auto type : { k_town_life, k_town_order })
					if (m_type == k_town_none || m_type == type)
						limit_choices(get_possible_town_school_skills(type));
			}

			void limit_choices(t_skill_set const& school)
			{
				constexpr i32 taught = 4;
				i32 allowed = 0;
				i32 required = 0;

				for (i32 row = 0; row < m_list.count(); ++row)
					if (school[m_list.itemData(row)])
					{
						allowed += m_list.check(row) != k_excluded;
						required += m_list.check(row) == k_required;
					}
				for (i32 row = 0; row < m_list.count(); ++row)
				{
					if (!school[m_list.itemData(row)])
						continue;
					if (allowed <= taught)
					{
						if (m_list.check(row) != k_excluded)
							m_list.enableItem(row, false);
					}
					else if (required >= taught && m_list.check(row) != k_required)
						m_list.enableItem(row, false);
				}
			}
		};

		class t_guild : public Page
		{
		public:
			explicit t_guild(t_editor_town& town)
				: Page(IDD_TOWN_SPELLS), m_town(town), m_required(town.get_required_spells()), m_allowed(town.get_potential_spells()),
				  m_buildings(get<Combo>(IDC_MAGE_GUILD_BUILDING)), m_levels(get<Combo>(IDC_SPELL_LEVEL)),
				  m_required_list(get<CheckList>(IDC_REQUIRED_SPELLS)), m_allowed_list(get<CheckList>(IDC_POTENTIAL_SPELLS))
			{
				translate_dialog(*this);
				onSelect(IDC_MAGE_GUILD_BUILDING, &t_guild::fill_spells);
				onSelect(IDC_SPELL_LEVEL, &t_guild::fill_spells);
				onCheck(IDC_REQUIRED_SPELLS, &t_guild::require);
				onCheck(IDC_POTENTIAL_SPELLS, &t_guild::allow);
			}

			bool changed = false;

			void onInit() override
			{
				m_buildings.add(k_town_properties_spell_mage_guild_str);
				m_buildings.add(k_town_properties_spell_first_library_str);
				m_buildings.add(k_town_properties_spell_second_library_str);
				m_buildings.select(0);
				for (i32 level = 1; level <= 5; ++level)
					m_levels.add(std::to_string(level));
				m_levels.select(0);
				fill_spells();
			}

			void onOK() override
			{
				changed = m_required != m_town.get_required_spells() || m_allowed != m_town.get_potential_spells();
				m_town.set_required_spells(m_required);
				m_town.set_potential_spells(m_allowed);
			}

		private:
			t_editor_town& m_town;
			t_editor_town::t_spell_set m_required;
			t_editor_town::t_spell_set m_allowed;
			Combo& m_buildings;
			Combo& m_levels;
			CheckList& m_required_list;
			CheckList& m_allowed_list;

			t_town_type alignment() const
			{
				auto type = m_town.get_type();

				switch (m_buildings.selected())
				{
				case 1:
					return type == k_town_life ? k_town_nature : t_town_type(type - 1);
				case 2:
					return type == k_town_nature ? k_town_life : t_town_type(type + 1);
				default:
					return type;
				}
			}

			void fill_spells()
			{
				auto school = alignment();

				m_required_list.clear();
				m_allowed_list.clear();
				for (i32 i = k_spell_acid; i < k_spell_count; ++i)
				{
					auto spell = t_spell(i);

					if (!spell_is(spell, k_spell_property_teachable) || get_spell_alignment(spell) != school ||
					    get_spell_level(spell) != m_levels.selected() + 1)
						continue;
					for (auto list : { &m_required_list, &m_allowed_list })
						list->setItemData(list->add(get_spell_name(spell)), i);
				}
				update();
			}

			void require()
			{
				i32 row = m_required_list.selected();
				auto spell = m_required_list.itemData(row);

				m_required[spell] = m_required_list.check(row) != 0;
				if (m_required[spell])
					m_allowed.set(spell);
				update();
			}

			void allow()
			{
				i32 row = m_allowed_list.selected();
				auto spell = m_allowed_list.itemData(row);

				m_allowed[spell] = m_allowed_list.check(row) != 0;
				if (!m_allowed[spell])
					m_required.reset(spell);
				update();
			}

			void update()
			{
				i32 count = get_mage_guild_spell_count(m_levels.selected() + 1, m_buildings.selected() != 0);
				i32 required = 0;
				i32 allowed = 0;

				for (i32 row = 0; row < m_required_list.count(); ++row)
				{
					auto spell = m_required_list.itemData(row);

					m_required_list.setCheck(row, m_required[spell]);
					m_allowed_list.setCheck(row, m_allowed[m_allowed_list.itemData(row)]);
					required += m_required_list.check(row);
					allowed += m_allowed_list.check(row);
				}
				for (i32 row = 0; row < m_required_list.count(); ++row)
				{
					m_required_list.enableItem(row, required != count || m_required_list.check(row));
					m_allowed_list.enableItem(row, allowed != count || !m_allowed_list.check(row));
				}
			}
		};
	}

	bool edit(t_editor_town_base& town, t_edit_adv_object_context const& context)
	{
		auto* fixed = dynamic_cast<t_editor_town*>(&town);
		auto type = fixed ? fixed->get_type() : k_town_none;
		t_town_page general(town, context);
		t_buildings buildings(town, type);
		std::optional<t_school> school;
		std::optional<t_guild> guild;
		auto events = events_page(town, context);
		t_ai_page ai(town.get_ai_importance());
		dialogs::Sheet sheet(properties_title(town));

		sheet.addPage(general);
		sheet.addPage(buildings);
		if (!fixed || get_possible_town_school_skills(type).any())
			sheet.addPage(school.emplace(town, type));
		if (events)
			sheet.addPage(*events);
		sheet.addPage(ai);
		if (fixed && type != k_town_might)
			sheet.addPage(guild.emplace(*fixed));
		if (sheet.run() != IDOK)
			return false;
		bool changed = general.apply();

		if (ai.importance != town.get_ai_importance())
		{
			town.set_ai_importance(ai.importance);
			changed = true;
		}
		return changed || buildings.changed || (school && school->changed) || (events && events->changed())
		       || (guild && guild->changed);
	}
}
