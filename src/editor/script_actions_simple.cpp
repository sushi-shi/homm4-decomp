// The dialogs for the actions that hold no other action, from the original's create_script_action.cpp and in its order.
#include "precompiled.h"

#include "script_actions.h"

#include <algorithm>
#include <charconv>
#include <limits>

#include "building_traits.h"
#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "creature_traits.h"
#include "edit_script_context_info.h"
#include "editor_building_traits.h"
#include "editor_player_name.h"
#include "installed_expansion.h"
#include "inventory.h"
#include "random_town_building_traits.h"
#include "skill_properties.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;
	using editor::add_choice;
	using editor::add_factories;
	using editor::first_target;
	using editor::init_target_box;
	using editor::t_action_dialog;
	using editor::t_action_of;
	using editor::t_script_place;
	using editor::take_choice;

	using t_action_ptr = std::unique_ptr<t_editor_script_action>;

	// A number with arrows. It goes back into its range when the focus leaves it.
	struct t_number_box
	{
		i32 edit;
		i32 arrows;
		i32 minimum;
		i32 maximum;

		void show(Dialog& dialog, i32 number) const
		{
			auto& field = dialog.get<Edit>(edit);

			field.setLimit(i32(std::to_string(maximum).size()));
			// Windows' arrows go no further. More can be typed.
			dialog.get<Spin>(arrows).setRange(minimum, std::min<i32>(maximum, std::numeric_limits<i16>::max()));
			field.setText(std::to_string(number));
			dialog.on(Event::FocusLost, edit, [box = *this, &dialog, &field](i32, i32) {
				if (box.typed(dialog) != box.number(dialog))
					field.setText(std::to_string(box.number(dialog)));
				return true;
			});
		}

		i32 number(Dialog const& dialog) const { return std::clamp(typed(dialog), minimum, maximum); }

	private:
		i32 typed(Dialog const& dialog) const
		{
			auto text = dialog.control(edit).text();
			i32 number = 0;

			std::from_chars(text.data(), text.data() + text.size(), number);
			return number;
		}
	};

	template <t_script_action_type t_type>
	class t_simple_action_dialog : public t_action_dialog
	{
	public:
		t_simple_action_dialog(t_script_place const&, t_action_of<t_type> const*) : t_action_dialog(IDD_SCRIPT_SIMPLE) {}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(); }
	};

	// Whom the action is for.
	template <class t_target>
	class t_targeted_action_dialog : public t_action_dialog
	{
	public:
		void onInit() override { init_target_box(*this, m_where, m_target); }

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_TARGET, m_target);
			return true;
		}

	protected:
		template <class t_action>
		t_targeted_action_dialog(i32 id, t_script_place const& place, t_action const* action)
			: t_action_dialog(id), m_where(place.where), m_target(action ? action->get_target() : first_target<t_target>(place.where))
		{
		}

		t_target get_target() const { return m_target; }

	private:
		t_script_context m_where;
		t_target m_target;
	};

	template <t_script_action_type t_type>
	class t_simple_player_action_dialog : public t_targeted_action_dialog<t_script_player_target>
	{
	public:
		t_simple_player_action_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_SIMPLE_PLAYER_ACTION, place, action)
		{
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(get_target()); }
	};

	template <t_script_action_type t_type>
	class t_set_player_message_dialog : public t_targeted_action_dialog<t_script_player_target>
	{
	public:
		t_set_player_message_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_SET_CONDITION_TEXT, place, action), m_text(action ? action->get_text() : "")
		{
		}

		void onInit() override
		{
			t_targeted_action_dialog::onInit();
			control(IDC_SCRIPT_PLAYER_MESSAGE).setText(m_text);
		}

		bool apply() override
		{
			m_text = remove_carriage_returns(control(IDC_SCRIPT_PLAYER_MESSAGE).text());
			return t_targeted_action_dialog::apply();
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(get_target(), m_text); }

	private:
		std::string m_text;
	};

	template <t_script_action_type t_type>
	class t_artifact_action_dialog : public t_targeted_action_dialog<t_script_stack_target>
	{
	public:
		t_artifact_action_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_ARTIFACT_ACTION, place, action),
			  m_list(action ? action->get_artifacts() : editor::t_backpack::t_artifacts(), IDD_SCRIPT_ARTIFACT_LIST)
		{
		}

		void onInit() override
		{
			t_targeted_action_dialog::onInit();
			editor::place_panel(*this, IDC_PANE, m_list);
		}

		bool apply() override
		{
			t_targeted_action_dialog::apply();
			if (!m_list.artifacts().empty())
				return true;
			editor::refuse_action(k_script_action_requires_at_least_one_artifact_str);
			return false;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(get_target(), m_list.artifacts()); }

	private:
		editor::t_backpack m_list;
	};

	template <class t_target>
	class t_adjustment_action_dialog : public t_targeted_action_dialog<t_target>
	{
	public:
		void onInit() override
		{
			t_targeted_action_dialog<t_target>::onInit();
			m_box.show(*this, m_adjustment);
		}

		bool apply() override
		{
			m_adjustment = m_box.number(*this);
			return t_targeted_action_dialog<t_target>::apply();
		}

	protected:
		template <class t_action>
		t_adjustment_action_dialog(i32 id, t_script_place const& place, t_action const* action, i32 maximum)
			: t_targeted_action_dialog<t_target>(id, place, action),
			  m_box{ IDC_SCRIPT_ADJUSTMENT, IDC_SCRIPT_ADJUSTMENT_SPIN, 1, maximum }, m_adjustment(action ? action->get_adjustment() : 1)
		{
		}

		i32 get_adjustment() const { return m_adjustment; }

	private:
		t_number_box m_box;
		i32 m_adjustment;
	};

	template <t_script_action_type t_type>
	class t_adjust_hero_attribute_dialog : public t_adjustment_action_dialog<t_script_hero_target>
	{
	public:
		t_adjust_hero_attribute_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_adjustment_action_dialog(IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE, place, action, t_action_of<t_type>::k_maximum_adjustment),
			  m_is_permanent(action && action->is_permanent())
		{
		}

		void onInit() override
		{
			t_adjustment_action_dialog::onInit();
			setRadio(IDC_SCRIPT_NEXT_BATTLE, m_is_permanent);
		}

		bool apply() override
		{
			m_is_permanent = get<Button>(IDC_SCRIPT_PERMANENT).check() != 0;
			return t_adjustment_action_dialog::apply();
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_action_of<t_type>>(get_target(), get_adjustment(), m_is_permanent);
		}

	private:
		bool m_is_permanent;
	};

	// The kinds with an amount and nothing else have dialogs that differ in their texts.
	template <t_script_action_type t_type>
	constexpr i32 k_amount_dialog = 0;
	template <>
	constexpr i32 k_amount_dialog<k_script_decrease_luck> = IDD_SCRIPT_ADJUST_LUCK_OR_MORALE;
	template <>
	constexpr i32 k_amount_dialog<k_script_decrease_morale> = IDD_SCRIPT_ADJUST_LUCK_OR_MORALE;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_luck> = IDD_SCRIPT_ADJUST_LUCK_OR_MORALE;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_morale> = IDD_SCRIPT_ADJUST_LUCK_OR_MORALE;
	template <>
	constexpr i32 k_amount_dialog<k_script_decrease_cur_spell_points> = IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_cur_spell_points> = IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_cur_movement> = IDD_SCRIPT_INCREASE_CUR_MOVEMENT;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_experience> = IDD_SCRIPT_INCREASE_EXPERIENCE;
	template <>
	constexpr i32 k_amount_dialog<k_script_increase_experience_level> = IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL;

	template <class t_action>
	using t_target_of = decltype(std::declval<t_action const&>().get_target());

	template <t_script_action_type t_type>
	class t_simple_adjustment_dialog : public t_adjustment_action_dialog<t_target_of<t_action_of<t_type>>>
	{
		using t_action = t_action_of<t_type>;
		static_assert(k_amount_dialog<t_type> != 0);

	public:
		t_simple_adjustment_dialog(t_script_place const& place, t_action const* action)
			: t_adjustment_action_dialog<t_target_of<t_action>>(k_amount_dialog<t_type>, place, action, t_action::k_maximum_adjustment)
		{
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action>(this->get_target(), this->get_adjustment()); }
	};

	t_number_box material_box(t_material material)
	{
		struct t_controls
		{
			i32 edit;
			i32 arrows;
		};
		static t_controls const k_controls[k_material_count] = {
			{ IDC_SCRIPT_GOLD, IDC_SCRIPT_GOLD_SPIN },       { IDC_SCRIPT_WOOD, IDC_SCRIPT_WOOD_SPIN },
			{ IDC_SCRIPT_ORE, IDC_SCRIPT_ORE_SPIN },         { IDC_SCRIPT_CRYSTAL, IDC_SCRIPT_CRYSTAL_SPIN },
			{ IDC_SCRIPT_SULFUR, IDC_SCRIPT_SULFUR_SPIN },   { IDC_SCRIPT_MERCURY, IDC_SCRIPT_MERCURY_SPIN },
			{ IDC_SCRIPT_GEMS, IDC_SCRIPT_GEMS_SPIN },
		};
		auto range = get_script_material_range(material);

		return { k_controls[material].edit, k_controls[material].arrows, range.minimum, range.maximum };
	}

	// Retail bug: the crystal's label says "Ore:" too. The resource names the wrong text, though the table has the right one.
	template <t_script_action_type t_type>
	class t_material_action_dialog : public t_targeted_action_dialog<t_script_player_target>
	{
	public:
		t_material_action_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_MATERIAL_ACTION, place, action),
			  m_materials(action ? action->get_materials() : t_editor_script_material_action_base::t_materials(0))
		{
		}

		void onInit() override
		{
			t_targeted_action_dialog::onInit();
			for (auto material = k_gold; material < k_material_count; enum_incr(material))
				material_box(material).show(*this, m_materials[material]);
		}

		bool apply() override
		{
			t_targeted_action_dialog::apply();
			for (auto material = k_gold; material < k_material_count; enum_incr(material))
				m_materials[material] = material_box(material).number(*this);
			if (std::any_of(m_materials.begin(), m_materials.end(), [](i32 amount) { return amount > 0; }))
				return true;
			editor::refuse_action(k_script_action_requires_at_least_one_material_str);
			control(IDC_SCRIPT_GOLD).focus();
			return false;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(get_target(), m_materials); }

	private:
		t_editor_script_material_action_base::t_materials m_materials;
	};

	class t_give_spell_dialog : public t_targeted_action_dialog<t_script_hero_target>
	{
	public:
		t_give_spell_dialog(t_script_place const& place, t_editor_script_give_spell const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_GIVE_SPELL, place, action), m_spell(action ? action->get_spell() : k_spell_bless)
		{
		}

		void onInit() override
		{
			auto& box = get<Combo>(IDC_SCRIPT_SPELL);

			t_targeted_action_dialog::onInit();
			for (auto spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
				if (is_teachable(spell))
					add_choice(box, get_spell_name(spell), spell);
			box.select(box.itemWith(m_spell));
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_SPELL, m_spell);
			return t_targeted_action_dialog::apply();
		}

		t_action_ptr get_action() const override { return std::make_unique<t_editor_script_give_spell>(get_target(), m_spell); }

	private:
		t_spell m_spell;
	};

	class t_change_owner_dialog : public t_action_dialog
	{
	public:
		t_change_owner_dialog(t_script_place const&, t_editor_script_change_owner const* action)
			: t_action_dialog(IDD_SCRIPT_CHANGE_OWNER), m_owner(action ? action->get_owner_color() : k_player_gray)
		{
		}

		void onInit() override
		{
			auto& box = get<Combo>(IDC_SCRIPT_OWNER);

			for (auto color = k_player_red; color < k_player_color_count; enum_incr(color))
				add_choice(box, get_editor_player_name(color), color);
			box.select(box.itemWith(m_owner));
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_OWNER, m_owner);
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_editor_script_change_owner>(m_owner); }

	private:
		t_player_color m_owner;
	};

	void init_skill_box(Dialog& dialog, t_skill_type selected)
	{
		auto& box = dialog.get<Combo>(IDC_SCRIPT_SKILL);

		for (auto skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
			add_choice(box, get_name(skill), skill);
		box.select(box.itemWith(selected));
	}

	class t_increase_skill_dialog : public t_adjustment_action_dialog<t_script_hero_target>
	{
	public:
		t_increase_skill_dialog(t_script_place const& place, t_editor_script_increase_skill const* action)
			: t_adjustment_action_dialog(IDD_SCRIPT_INCREASE_SKILL, place, action, k_skill_mastery_count),
			  m_skill_type(action ? action->get_skill_type() : k_skill_tactics)
		{
		}

		void onInit() override
		{
			t_adjustment_action_dialog::onInit();
			init_skill_box(*this, m_skill_type);
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_SKILL, m_skill_type);
			return t_adjustment_action_dialog::apply();
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_editor_script_increase_skill>(get_target(), m_skill_type, get_adjustment());
		}

	private:
		t_skill_type m_skill_type;
	};

	class t_give_skill_dialog : public t_targeted_action_dialog<t_script_hero_target>
	{
	public:
		t_give_skill_dialog(t_script_place const& place, t_editor_script_give_skill const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_GIVE_SKILL, place, action), m_skill_type(action ? action->get_skill_type() : k_skill_tactics),
			  m_mastery(action ? action->get_mastery() : k_mastery_basic)
		{
		}

		void onInit() override
		{
			t_targeted_action_dialog::onInit();
			init_skill_box(*this, m_skill_type);
			setRadio(IDC_MASTERY_BASIC, m_mastery);
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_SKILL, m_skill_type);
			m_mastery = t_skill_mastery(radio(IDC_MASTERY_BASIC));
			return t_targeted_action_dialog::apply();
		}

		t_action_ptr get_action() const override
		{
			return std::make_unique<t_editor_script_give_skill>(get_target(), m_skill_type, m_mastery);
		}

	private:
		t_skill_type m_skill_type;
		t_skill_mastery m_mastery;
	};

	template <t_script_action_type t_type>
	class t_creature_action_dialog : public t_targeted_action_dialog<t_script_army_target>
	{
	public:
		t_creature_action_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_targeted_action_dialog(IDD_SCRIPT_CREATURE_ACTION, place, action),
			  m_creature_type(action ? action->get_creature_type() : k_creature_air_elemental), m_quantity(action ? action->get_quantity() : 1)
		{
		}

		void onInit() override
		{
			auto& box = get<Combo>(IDC_CREATURE_TYPE);

			t_targeted_action_dialog::onInit();
			for (auto type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
				if (get_traits(type).expansion <= get_installed_expansion())
					add_choice(box, get_creature_name(type, 2, false, false), type);
			box.select(box.itemWith(m_creature_type));
			k_box.show(*this, m_quantity);
		}

		bool apply() override
		{
			take_choice(*this, IDC_CREATURE_TYPE, m_creature_type);
			m_quantity = k_box.number(*this);
			return t_targeted_action_dialog::apply();
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(get_target(), m_creature_type, m_quantity); }

	private:
		static constexpr t_number_box k_box{ IDC_CREATURE_QUANTITY, IDC_SCRIPT_CREATURE_QUANTITY_SPIN, 1,
			                                 t_editor_script_creature_action_base::k_maximum_quantity };
		t_creature_type m_creature_type;
		i32 m_quantity;
	};

	// A name on the map. Any other text is accepted, also none.
	template <class t_action>
	class t_name_action_dialog : public t_action_dialog
	{
	public:
		void onInit() override
		{
			auto& box = get<Combo>(m_box);

			for (auto const& name : m_names)
				box.add(name);
			box.setText(m_name);
		}

		bool apply() override
		{
			m_name = control(m_box).text();
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action>(m_name); }

	protected:
		t_name_action_dialog(i32 id, i32 box, t_editor_name_set const& names, std::string const& name)
			: t_action_dialog(id), m_box(box), m_names(names), m_name(name)
		{
		}

	private:
		i32 m_box;
		t_editor_name_set const& m_names;
		std::string m_name;
	};

	class t_delete_adv_objects_dialog : public t_name_action_dialog<t_editor_script_delete_adv_objects>
	{
	public:
		t_delete_adv_objects_dialog(t_script_place const& place, t_editor_script_delete_adv_objects const* action)
			: t_name_action_dialog(IDD_SCRIPT_DELETE_ADV_OBJECTS, IDC_SCRIPT_DELETION_MARKER_NAME, place.context.get_deletion_marker_names(),
			                action ? action->get_marker_name() : "")
		{
		}
	};

	class t_trigger_event_dialog : public t_name_action_dialog<t_editor_script_trigger_event>
	{
	public:
		t_trigger_event_dialog(t_script_place const& place, t_editor_script_trigger_event const* action)
			: t_name_action_dialog(IDD_SCRIPT_TRIGGER_EVENT, IDC_EVENT_NAME, place.context.get_triggerable_event_names(),
			                action ? action->get_event_name() : "")
		{
		}
	};

	template <t_script_action_type t_type>
	class t_adjust_population_dialog : public t_action_dialog
	{
	public:
		t_adjust_population_dialog(t_script_place const& place, t_action_of<t_type> const* action)
			: t_action_dialog(IDD_SCRIPT_ADJUST_POPULATION), m_town(place.context.get_town_type()),
			  m_dwelling_number(action ? action->get_dwelling_number() : 0), m_adjustment(action ? action->get_adjustment() : 1)
		{
		}

		void onInit() override
		{
			auto& box = get<Combo>(IDC_SCRIPT_DWELLING);

			for (i32 i = 0; i < t_editor_script_adjust_population_base::k_dwelling_count; ++i)
				add_choice(box, get_building_name(m_town, enum_add(k_building_dwelling_1, i)), i);
			box.select(box.itemWith(m_dwelling_number));
			k_box.show(*this, m_adjustment);
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_DWELLING, m_dwelling_number);
			m_adjustment = k_box.number(*this);
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_action_of<t_type>>(m_dwelling_number, m_adjustment); }

	private:
		static constexpr t_number_box k_box{ IDC_SCRIPT_ADJUSTMENT, IDC_SCRIPT_ADJUSTMENT_SPIN, 1,
			                                 t_editor_script_adjust_population_base::k_maximum_adjustment };
		t_town_type m_town;
		i32 m_dwelling_number;
		i32 m_adjustment;
	};

	bool has_building(t_town_type town, t_town_building building)
	{
		return town != k_town_none ? town_has_building(town, building) : random_town_has_building(building);
	}

	t_town_building first_building(t_town_type town)
	{
		auto building = k_building_village_hall;

		while (!has_building(town, building))
			enum_incr(building);
		return building;
	}

	class t_build_building_dialog : public t_action_dialog
	{
	public:
		t_build_building_dialog(t_script_place const& place, t_editor_script_build_building const* action)
			: t_action_dialog(IDD_SCRIPT_BUILD_BUILDING), m_town(place.context.get_town_type()),
			  m_building(action ? action->get_building() : first_building(m_town))
		{
		}

		void onInit() override
		{
			auto& box = get<Combo>(IDC_SCRIPT_BUILDING);

			for (auto building = k_building_village_hall; building < k_town_building_count; enum_incr(building))
				if (has_building(m_town, building))
					add_choice(box, get_building_name(m_town, building), building);
			box.select(box.itemWith(m_building));
		}

		bool apply() override
		{
			take_choice(*this, IDC_SCRIPT_BUILDING, m_building);
			return true;
		}

		t_action_ptr get_action() const override { return std::make_unique<t_editor_script_build_building>(m_building); }

	private:
		t_town_type m_town;
		t_town_building m_building;
	};
}

void editor::add_simple_factories(t_action_dialog_table& factories)
{
	add_factories<t_simple_action_dialog, k_script_no_op, k_script_remove_script, k_script_remove_this_adv_object>(factories);
	add_factories<t_simple_player_action_dialog, k_script_clear_loss_condition_text, k_script_clear_loss_message,
	              k_script_clear_victory_condition_text, k_script_clear_victory_message, k_script_disable_std_victory_condition,
	              k_script_enable_std_victory_condition, k_script_lose, k_script_win>(factories);
	add_factories<t_set_player_message_dialog, k_script_set_loss_condition_text, k_script_set_loss_message,
	              k_script_set_victory_condition_text, k_script_set_victory_message>(factories);
	add_factories<t_artifact_action_dialog, k_script_give_artifacts, k_script_take_artifacts>(factories);
	add_factories<t_adjust_hero_attribute_dialog, k_script_decrease_damage, k_script_decrease_max_hit_points,
	              k_script_decrease_max_spell_points, k_script_decrease_speed, k_script_increase_damage,
	              k_script_increase_max_hit_points, k_script_increase_max_spell_points, k_script_increase_speed>(factories);
	add_factories<t_simple_adjustment_dialog, k_script_decrease_cur_spell_points, k_script_increase_cur_spell_points,
	              k_script_increase_experience, k_script_increase_experience_level, k_script_decrease_luck, k_script_decrease_morale,
	              k_script_increase_luck, k_script_increase_morale, k_script_increase_cur_movement>(factories);
	add_factories<t_material_action_dialog, k_script_give_materials, k_script_take_materials>(factories);
	add_factories<t_creature_action_dialog, k_script_give_creatures, k_script_take_creatures>(factories);
	add_factories<t_adjust_population_dialog, k_script_decrease_population, k_script_increase_population>(factories);
	factories[k_script_give_spell] = &create_action_dialog<t_give_spell_dialog, k_script_give_spell>;
	factories[k_script_change_owner] = &create_action_dialog<t_change_owner_dialog, k_script_change_owner>;
	factories[k_script_increase_skill] = &create_action_dialog<t_increase_skill_dialog, k_script_increase_skill>;
	factories[k_script_give_skill] = &create_action_dialog<t_give_skill_dialog, k_script_give_skill>;
	factories[k_script_delete_adv_objects] = &create_action_dialog<t_delete_adv_objects_dialog, k_script_delete_adv_objects>;
	factories[k_script_trigger_event] = &create_action_dialog<t_trigger_event_dialog, k_script_trigger_event>;
	factories[k_script_build_building] = &create_action_dialog<t_build_building_dialog, k_script_build_building>;
}
