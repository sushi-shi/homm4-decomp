#include "precompiled.h"

#include "inventory.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "campaign_editor_strings.h"
#include "control_items.h"
#include "edit_adv_object_context.h"
#include "edit_object.h"
#include "editor_building_traits.h"
#include "editor_layout.h"
#include "editor_town.h"
#include "enum_operators.h"
#include "events.h"
#include "is_blank.h"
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

		// k_town_none if the game chooses it.
		t_town_type town_type(t_editor_town_base const& object)
		{
			auto const* town = dynamic_cast<t_editor_town const*>(&object);

			return town ? town->get_type() : k_town_none;
		}

		// A town cannot keep a blank name: the sheet cannot be closed with OK before.
		class t_general_page_client
		{
		public:
			virtual void disable_ok_button() = 0;
			virtual void enable_ok_button() = 0;

		protected:
			~t_general_page_client() = default;
		};

		class t_general_page_base : public Page
		{
		public:
			t_general_page_base(t_general_page_client& client, t_editor_town_base& object, t_edit_adv_object_context const& context);

			bool is_modified() const { return m_modified; }

		protected:
			void                onInit() override;
			void                onHide() override;
			void                onOK() override;
			virtual std::string get_alignment_text() const = 0;
			void                on_change_name();
			void                on_custom_garrison_clicked();
			void                on_custom_name_clicked();

			void set_modified() { m_modified = true; }

		private:
			void        init_garrison_dialog();
			std::string get_given_name() const; // empty if the game chooses the name
			void        init_owner_box();
			void        read_name();
			void        init_alignment_text();
			void        init_name_controls();

			t_general_page_client&           m_client;
			t_editor_town_base&              m_object;
			t_edit_adv_object_context const& m_context;
			bool                             m_modified;
			t_player_color                   m_owner;
			std::string                      m_name; // kept while the game chooses the name
			bool                             m_has_valid_name;
			bool                             m_has_custom_name;
			bool                             m_has_custom_garrison;
			Control&                         m_alignment_text;

		protected:
			Button& m_link_button; // the kind of the town is that of a player
			Combo&  m_linked_player_box;

		private:
			Combo&   m_owner_box;
			Edit&    m_name_edit;
			Button&  m_custom_name_button;
			Button&  m_custom_garrison_button;
			t_troops m_troops_dialog;
		};

		t_general_page_base::t_general_page_base(t_general_page_client& client, t_editor_town_base& object,
		                                         t_edit_adv_object_context const& context)
			: Page(IDD_TOWN_PROPERTIES), m_client(client), m_object(object), m_context(context), m_modified(false),
			  m_owner(object.get_owner()), m_has_valid_name(true), m_has_custom_name(false),
			  m_has_custom_garrison(object.get_garrison() != nullptr), m_alignment_text(control(IDC_ALIGNMENT)),
			  m_link_button(get<Button>(IDC_LINK_TOWN_TO_PLAYER)), m_linked_player_box(get<Combo>(IDC_LINK_PLAYER_COLOR)),
			  m_owner_box(get<Combo>(IDC_OWNER)), m_name_edit(get<Edit>(IDC_NAME)),
			  m_custom_name_button(get<Button>(IDC_CUSTOM_TOWN_NAME)),
			  m_custom_garrison_button(get<Button>(IDC_CUSTOM_TOWN_GARRISON)),
			  m_troops_dialog(IDD_TOWN_TROOPS, object.get_garrison(), context)
		{
			translate_dialog(*this);
			onChange(IDC_NAME, &t_general_page_base::on_change_name);
			onClick(IDC_CUSTOM_TOWN_GARRISON, &t_general_page_base::on_custom_garrison_clicked);
			onClick(IDC_CUSTOM_TOWN_NAME, &t_general_page_base::on_custom_name_clicked);
		}

		void t_general_page_base::onInit()
		{
			m_modified = false;
			m_owner = m_object.get_owner();
			read_name();
			m_has_custom_name = !m_name.empty();
			init_alignment_text();
			init_owner_box();
			init_name_controls();
			init_garrison_dialog();
		}

		void t_general_page_base::onHide()
		{
			if (m_has_custom_garrison)
				m_troops_dialog.keep();
		}

		void t_general_page_base::onOK()
		{
			t_editor_army_troops const* garrison = m_object.get_garrison();
			bool is_garrison_changed = m_has_custom_garrison ? !garrison || !(m_troops_dialog.troops == *garrison) : garrison != nullptr;

			t_player_color owner = static_cast<t_player_color>(m_owner_box.itemData(m_owner_box.selected()));
			std::string    name = get_given_name();

			m_modified = m_modified || is_garrison_changed || owner != m_object.get_owner() || name != m_object.get_given_name();
			m_object.set_owner(owner);
			m_object.set_given_name(name);
			if (is_garrison_changed)
				m_object.set_garrison(m_has_custom_garrison ? std::make_unique<t_editor_army_troops>(m_troops_dialog.troops) : nullptr);
		}

		void t_general_page_base::read_name()
		{
			m_name = m_object.get_given_name();
			m_has_valid_name = true;
		}

		void t_general_page_base::on_change_name()
		{
			if (!m_name_edit.isEnabled())
				return;

			bool had_valid_name = m_has_valid_name;

			m_name = m_name_edit.text();
			m_has_valid_name = !is_blank(m_name);
			if (m_has_valid_name)
			{
				if (!had_valid_name)
					m_client.enable_ok_button();
			}
			else if (had_valid_name)
				m_client.disable_ok_button();
		}

		void t_general_page_base::on_custom_garrison_clicked()
		{
			m_has_custom_garrison = !m_has_custom_garrison;
			m_custom_garrison_button.setCheck(m_has_custom_garrison);
			m_troops_dialog.enable(m_has_custom_garrison);
		}

		// The edit hears of a text only while it is enabled. So a name that nobody has typed yet is no name, and OK takes it.
		void t_general_page_base::on_custom_name_clicked()
		{
			m_has_custom_name = !m_has_custom_name;
			m_custom_name_button.setCheck(m_has_custom_name);
			if (m_has_custom_name)
			{
				if (!m_has_valid_name)
					m_client.disable_ok_button();
				m_name_edit.setText(m_name);
				m_name_edit.enable();
				m_name_edit.focus();
			}
			else
			{
				m_name_edit.enable(false);
				m_name_edit.setText(k_unknown_str);
				if (!m_has_valid_name)
					m_client.enable_ok_button();
			}
		}

		std::string t_general_page_base::get_given_name() const
		{
			std::string result;

			if (m_has_custom_name)
				result = m_name;
			return result;
		}

		void t_general_page_base::init_alignment_text()
		{
			m_alignment_text.setText(get_alignment_text());
		}

		void t_general_page_base::init_garrison_dialog()
		{
			place_panel(*this, IDC_PANE, m_troops_dialog);
			m_custom_garrison_button.setCheck(m_has_custom_garrison);
			if (!m_has_custom_garrison)
				m_troops_dialog.enable(false);
		}

		void t_general_page_base::init_name_controls()
		{
			if (m_has_custom_name)
				m_name_edit.setText(m_name);
			else
			{
				m_name_edit.enable(false);
				m_name_edit.setText(k_unknown_str);
			}
			m_custom_name_button.setCheck(m_has_custom_name);
		}

		void t_general_page_base::init_owner_box()
		{
			fill_owners(m_owner_box, m_owner);
			m_owner_box.enable(m_context.has_players());
		}

		class t_town_general_page : public t_general_page_base
		{
		public:
			t_town_general_page(t_general_page_client& client, t_editor_town& object, t_edit_adv_object_context const& context)
				: t_general_page_base(client, object, context), m_object(object)
			{
			}

		protected:
			void        onInit() override;
			std::string get_alignment_text() const override;

		private:
			t_editor_town& m_object;
		};

		std::string t_town_general_page::get_alignment_text() const
		{
			t_town_type type = m_object.get_type();

			return replace_keywords(k_town_alignment_fmt_str, "%town_type", get_town_type_name(type), "%alignment",
			                        get_alignment_name(type));
		}

		void t_town_general_page::onInit()
		{
			t_general_page_base::onInit();
			m_link_button.show(false);
			m_linked_player_box.show(false);
		}

		class t_random_town_general_page : public t_general_page_base
		{
		public:
			t_random_town_general_page(t_general_page_client& client, t_editor_random_town& object,
			                           t_edit_adv_object_context const& context)
				: t_general_page_base(client, object, context), m_object(object)
			{
				onClick(IDC_LINK_TOWN_TO_PLAYER, &t_random_town_general_page::on_link_clicked);
			}

		protected:
			void        onInit() override;
			void        onOK() override;
			std::string get_alignment_text() const override;
			void        on_link_clicked();

		private:
			t_editor_random_town& m_object;
		};

		std::string t_random_town_general_page::get_alignment_text() const
		{
			return k_unknown_str;
		}

		void t_random_town_general_page::onInit()
		{
			t_general_page_base::onInit();
			m_link_button.show();
			m_linked_player_box.show();
			for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			{
				i32 index = insert_item(m_linked_player_box, get_player_color_name(color), color);

				if (color == m_object.get_linked_player())
					m_linked_player_box.select(index);
			}
			if (m_object.get_linked_player() == k_player_gray)
				m_linked_player_box.select(0);
			m_link_button.setCheck(m_object.get_link_type() == k_link_player);
			on_link_clicked();
		}

		void t_random_town_general_page::onOK()
		{
			t_general_page_base::onOK();
			if (m_link_button.check())
			{
				if (m_object.get_link_type() != k_link_player)
					set_modified();

				t_player_color player = static_cast<t_player_color>(m_linked_player_box.itemData(m_linked_player_box.selected()));

				if (player != m_object.get_linked_player())
					set_modified();
				m_object.set_linked_player(player);
			}
			else if (m_object.get_link_type() != k_link_none)
			{
				set_modified();
				m_object.set_link_type(k_link_none);
			}
		}

		void t_random_town_general_page::on_link_clicked()
		{
			m_linked_player_box.enable(m_link_button.check() != 0);
		}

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

		class t_town_sheet : public Sheet, private t_general_page_client
		{
		public:
			t_town_sheet(t_editor_town_base& object, t_edit_adv_object_context const& context);

			bool is_modified() const
			{
				return m_general_page->is_modified() || m_building_page.changed || m_events_page->changed() || m_ai_data_modified
				       || (m_skills_page && m_skills_page->changed) || (m_spells_page && m_spells_page->changed);
			}

			void onOK() override;
			void disable_ok_button() override;
			void enable_ok_button() override;

		private:
			t_editor_town_base&                  m_object;
			std::unique_ptr<t_general_page_base> m_general_page;
			t_buildings                          m_building_page;
			std::optional<t_school>              m_skills_page; // none for a town without a school
			std::unique_ptr<t_object_page>       m_events_page;
			t_ai_page                            m_ai_data_page;
			bool                                 m_ai_data_modified;
			std::optional<t_guild>               m_spells_page; // none for a town of might, or for a random one
			Button&                              m_ok_button;
			i32                                  m_ok_button_disable_count;
		};

		t_town_sheet::t_town_sheet(t_editor_town_base& object, t_edit_adv_object_context const& context)
			: Sheet(properties_title(object)), m_object(object), m_building_page(object, town_type(object)),
			  m_events_page(events_page(object, context)), m_ai_data_page(object.get_ai_importance()), m_ai_data_modified(false),
			  m_ok_button(get<Button>(IDOK)), m_ok_button_disable_count(0)
		{
			t_general_page_client& client = *this;
			auto* town = dynamic_cast<t_editor_town*>(&object);

			if (town)
				m_general_page = std::make_unique<t_town_general_page>(client, *town, context);
			else
				m_general_page = std::make_unique<t_random_town_general_page>(client, dynamic_cast<t_editor_random_town&>(object), context);
			addPage(*m_general_page);
			addPage(m_building_page);
			if (!town || get_possible_town_school_skills(town->get_type()).any())
				addPage(m_skills_page.emplace(object, town_type(object)));
			addPage(*m_events_page);
			addPage(m_ai_data_page);
			if (town && town->get_type() != k_town_might)
				addPage(m_spells_page.emplace(*town));
		}

		void t_town_sheet::onOK()
		{
			Sheet::onOK();
			m_ai_data_modified = m_ai_data_page.importance != m_object.get_ai_importance();
			m_object.set_ai_importance(m_ai_data_page.importance);
		}

		void t_town_sheet::enable_ok_button()
		{
			if (--m_ok_button_disable_count == 0)
				m_ok_button.enable();
		}

		void t_town_sheet::disable_ok_button()
		{
			if (m_ok_button_disable_count++ == 0)
				m_ok_button.enable(false);
		}
	}

	bool edit(t_editor_town_base& town, t_edit_adv_object_context const& context)
	{
		t_town_sheet sheet(town, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}
}
