// The dialogs for the actions of the scripts: every kind, made anew and changed, and all actions of the installed maps.
#include "precompiled.h"

#include "editor_test.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <functional>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "creature_traits.h"
#include "edit_context.h"
#include "editor_adventure_map.h"
#include "editor_continuous_event.h"
#include "editor_creature_stack.h"
#include "editor_deletion_marker.h"
#include "editor_event_lists.h"
#include "editor_player_name.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_expression_subtypes.h"
#include "editor_script_expression_values.h"
#include "editor_script_target_names.h"
#include "editor_scriptable_object.h"
#include "editor_timed_event.h"
#include "editor_town.h"
#include "editor_triggerable_event.h"
#include "enum_operators.h"
#include "inventory.h"
#include "map_size.h"
#include "platform/file.h"
#include "scripts.h"
#include "skill_properties.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;
	// The window shows what a command throws in a message box, over which the script goes on. So it is told here.
	void check(bool ok, std::string const& description)
	{
		if (!ok)
			std::cerr << description << '\n';
		editor_test::check(ok, description);
	}

	using t_action_ptr = std::unique_ptr<t_editor_script_action>;

	// An empty map, and the dialogs for its scripts.
	struct t_desk
	{
		editor_test::t_session session;
		editor::t_document document{ std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1) };
		editor::t_edit_context map{ document };
		editor::t_town_context haven{ map, k_town_life };

		t_edit_script_context_info const& around(t_script_context where) const
		{
			if (where == k_script_context_town || where == k_script_context_town_and_enemy || where == k_script_context_town_and_visitor)
				return haven;
			return map;
		}

		void then(Script::Step step) { session.player.then(std::move(step)); }

		bool edit(t_action_ptr& action, t_script_context where)
		{
			bool changed = editor::edit_action(action, where, around(where));

			check(session.player.isDone(), "The dialog closed too early.");
			return changed;
		}
	};

	Dialog& pane(Dialog& dialog)
	{
		check(dialog.id() == IDD_CREATE_SCRIPT_ACTION, "Dialog " + std::to_string(dialog.id()) + " is not the one for an action.");
		return dialog.get<Dialog>(IDD_SCRIPT_ACTION_PANE);
	}

	// The fields of the kind that is chosen.
	Dialog& panel_of(Dialog& pane)
	{
		auto is_panel = [](Control* child) { return child->kind() == Kind::Panel; };
		auto& children = pane.children();

		check(std::count_if(children.begin(), children.end(), is_panel) == 1, "The kind has no fields, or those of another one stayed.");
		return static_cast<Dialog&>(**std::find_if(children.begin(), children.end(), is_panel));
	}

	Dialog& fields(Dialog& dialog) { return panel_of(pane(dialog)); }

	Dialog& fields(Dialog& dialog, i32 id)
	{
		auto& panel = fields(dialog);

		check(panel.id() == id, "The fields are " + std::to_string(panel.id()) + " instead of " + std::to_string(id) + ".");
		return panel;
	}

	void choose_item(Dialog& dialog, i32 id, i32 value)
	{
		i32 index = dialog.get<ItemControl>(id).itemWith(value);

		check(index != -1, "Control " + std::to_string(id) + " does not offer " + std::to_string(value) + ".");
		choose(dialog, id, index);
	}

	void choose_kind(Dialog& dialog, t_script_action_type type)
	{
		choose_item(pane(dialog), IDC_ACTION_TYPE, type);
	}

	std::string number(i32 value) { return std::to_string(value); }

	template <class t_action>
	t_action as(t_action_ptr const& action)
	{
		auto* same = dynamic_cast<t_action const*>(action.get());

		check(same, "The action is of another kind.");
		return *same;
	}

	i32 count(t_editor_name_set const& names)
	{
		i32 result = 0;

		for (auto name = names.begin(); name != names.end(); ++name)
			++result;
		return result;
	}

	t_script_player_target player(t_player_color color) { return t_script_player_target(k_script_player_target_first_color + i32(color)); }

	t_action_ptr nothing() { return std::make_unique<t_editor_script_simple_action<k_script_no_op>>(); }

	// The script as it comes back from a map.
	t_action_ptr reread(t_editor_script_action const& action)
	{
		std::stringbuf file;

		check(action.write(file), "The action could not be written.");
		auto again = t_editor_script_action::read(file, 3);

		check(again && again->equals(action), "The map has another action than the dialog.");
		return again;
	}

	// Presses OK in the message that comes over the dialog, and lets the player go on.
	void refuses(t_desk& desk, std::string const& reason)
	{
		desk.then([reason](Dialog& message) {
			check(message.id() != IDD_CREATE_SCRIPT_ACTION, "Nothing was refused.");
			bool found = std::any_of(message.children().begin(), message.children().end(),
                            [&](Control* control) { return control->text() == reason; });

			check(found, "Another message than \"" + reason + "\".");
			press(message, IDOK);
		});
	}

	// ----------------------------------------------------------------------------------------------------------------

	i32 dialog_of(t_script_action_type type)
	{
		switch (type)
		{
		case k_script_build_building: return IDD_SCRIPT_BUILD_BUILDING;
		case k_script_change_owner: return IDD_SCRIPT_CHANGE_OWNER;
		case k_script_clear_loss_condition_text:
		case k_script_clear_loss_message:
		case k_script_clear_victory_condition_text:
		case k_script_clear_victory_message:
		case k_script_disable_std_victory_condition:
		case k_script_enable_std_victory_condition:
		case k_script_lose:
		case k_script_win: return IDD_SCRIPT_SIMPLE_PLAYER_ACTION;
		case k_script_combat: return IDD_SCRIPT_COMBAT;
		case k_script_conditional: return IDD_SCRIPT_CONDITIONAL;
		case k_script_decrease_cur_spell_points:
		case k_script_increase_cur_spell_points: return IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS;
		case k_script_decrease_damage:
		case k_script_decrease_max_hit_points:
		case k_script_decrease_max_spell_points:
		case k_script_decrease_speed:
		case k_script_increase_damage:
		case k_script_increase_max_hit_points:
		case k_script_increase_max_spell_points:
		case k_script_increase_speed: return IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE;
		case k_script_decrease_luck:
		case k_script_decrease_morale:
		case k_script_increase_luck:
		case k_script_increase_morale: return IDD_SCRIPT_ADJUST_LUCK_OR_MORALE;
		case k_script_decrease_population:
		case k_script_increase_population: return IDD_SCRIPT_ADJUST_POPULATION;
		case k_script_delete_adv_objects: return IDD_SCRIPT_DELETE_ADV_OBJECTS;
		case k_script_display_text: return IDD_SCRIPT_DISPLAY_TEXT;
		case k_script_give_artifacts:
		case k_script_take_artifacts: return IDD_SCRIPT_ARTIFACT_ACTION;
		case k_script_give_creatures:
		case k_script_take_creatures: return IDD_SCRIPT_CREATURE_ACTION;
		case k_script_give_materials:
		case k_script_take_materials: return IDD_SCRIPT_MATERIAL_ACTION;
		case k_script_give_skill: return IDD_SCRIPT_GIVE_SKILL;
		case k_script_give_spell: return IDD_SCRIPT_GIVE_SPELL;
		case k_script_increase_cur_movement: return IDD_SCRIPT_INCREASE_CUR_MOVEMENT;
		case k_script_increase_experience: return IDD_SCRIPT_INCREASE_EXPERIENCE;
		case k_script_increase_experience_level: return IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL;
		case k_script_increase_skill: return IDD_SCRIPT_INCREASE_SKILL;
		case k_script_no_op:
		case k_script_remove_script:
		case k_script_remove_this_adv_object: return IDD_SCRIPT_SIMPLE;
		case k_script_question: return IDD_SCRIPT_QUESTION;
		case k_script_sequence: return IDD_SCRIPT_SEQUENCE;
		case k_script_set_boolean_variable:
		case k_script_set_numeric_variable: return IDD_SCRIPT_SET_VARIABLE;
		case k_script_set_loss_condition_text:
		case k_script_set_loss_message:
		case k_script_set_victory_condition_text:
		case k_script_set_victory_message: return IDD_SCRIPT_SET_CONDITION_TEXT;
		case k_script_trigger_event: return IDD_SCRIPT_TRIGGER_EVENT;
		default: throw std::runtime_error("An unknown kind of action.");
		}
	}

	// Every kind in every place that has it: a new one, which goes into a map and comes back, and the same again unchanged.
	void make_every_kind()
	{
		t_desk desk;
		std::array<bool, k_script_action_type_count> made{};
		i32 count = 0;

		for (auto where = k_script_context_hero; where < k_script_context_count; enum_incr(where))
			for (auto kind = k_script_build_building; kind < k_script_action_type_count; enum_incr(kind))
			{
				auto action = nothing();

				desk.then([&](Dialog& dialog) {
					auto& kinds = pane(dialog).get<Combo>(IDC_ACTION_TYPE);
					i32 index = kinds.itemWith(kind);

					check((index != -1) == available(kind, where), "Kind " + number(kind) + " is offered in place " + number(where)
           + " or not, against the rules.");
					if (index == -1)
					{
						press(dialog, IDCANCEL);
						return;
					}
					check(!kinds.itemText(index).empty() && kinds.itemText(index)[0] != '%', "Kind " + number(kind) + " has no name.");
					choose_kind(dialog, kind);
					auto& panel = fields(dialog, dialog_of(kind));

					for (auto* control : panel.children())
						check(control->text().find('%') == std::string::npos, "An untranslated text in the fields of kind " + number(kind));
					if (panel.find(IDC_SCRIPT_TARGET))
						check(panel.get<Combo>(IDC_SCRIPT_TARGET).selected() == 0, "The first target is not selected.");
					switch (kind)
					{
					case k_script_give_artifacts:
					case k_script_take_artifacts: press(panel.get<Dialog>(IDD_SCRIPT_ARTIFACT_LIST), IDC_NEW_BUTTON); break;
					case k_script_give_materials:
					case k_script_take_materials: type(panel, IDC_SCRIPT_GEMS, "3"); break;
					case k_script_set_boolean_variable:
					case k_script_set_numeric_variable: type(panel, IDC_VARIABLE_NAME, "met_gem"); break;
					case k_script_combat:
					{
						auto& troops = panel.get<Dialog>(IDD_SCRIPT_COMBAT_TROOPS).get<Dialog>(IDD_COMBAT_TROOPS);

						choose(panel, IDC_SCRIPT_COMBAT_TABS, 1);
						choose(troops, IDC_ARMY_TROOPS_LIST, 0);
						press(troops, IDC_NEW_EDIT_BUTTON);
						break;
					}
					default: break;
					}
					press(dialog, IDOK);
				});
				if (available(kind, where))
				{
					if (kind == k_script_give_artifacts || kind == k_script_take_artifacts)
						desk.then([](Dialog& dialog) {
							choose_item(dialog, IDC_ARTIFACT_LIST, k_artifact_adamantine_shield);
							press(dialog, IDOK);
						});
					if (kind == k_script_combat)
						desk.then([](Dialog& dialog) { press(dialog, IDOK); });
				}
				bool changed = desk.edit(action, where);

				// What does nothing is what there was before.
				check(changed == (available(kind, where) && kind != k_script_no_op), "Kind " + number(kind) + " was not made.");
				if (!available(kind, where))
					continue;
				check(action->get_type() == kind, "Another kind of action was made.");
				auto text = action->get_description(desk.around(where));

				check(!text.empty() && text.find('%') == std::string::npos, "The description is \"" + text + "\".");
				reread(*action);
				desk.then([&](Dialog& dialog) {
					check(pane(dialog).get<Combo>(IDC_ACTION_TYPE).selectedData(-1) == kind, "The dialog shows another kind.");
					fields(dialog, dialog_of(kind));
					press(dialog, IDOK);
				});
				check(!desk.edit(action, where), "The dialog changed kind " + number(kind) + " by itself.");
				made[kind] = true;
				++count;
			}
		check(std::count(made.begin(), made.end(), true) == k_script_action_type_count, "Some kinds cannot be made anywhere.");
		std::cout << count << " new actions of " << made.size() << " kinds.\n";
	}

	// ----------------------------------------------------------------------------------------------------------------

	// One kind after another in the same dialog, and Cancel.
	void change_kinds()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			check(dialog.text().find('%') == std::string::npos, "The dialog has no title.");
			choose_kind(dialog, k_script_increase_damage);
			auto& damage = fields(dialog, IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE);

			type(damage, IDC_SCRIPT_ADJUSTMENT, "44");
			choose_kind(dialog, k_script_increase_damage);
			check(fields(dialog).control(IDC_SCRIPT_ADJUSTMENT).text() == "44", "Choosing the same kind lost the amount.");
			// The same dialog for another kind begins anew.
			choose_kind(dialog, k_script_increase_speed);
			check(fields(dialog, IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE).control(IDC_SCRIPT_ADJUSTMENT).text() == "1",
         "Another kind kept the amount.");
			choose_kind(dialog, k_script_remove_script);
			press(dialog, IDCANCEL);
		});
		check(!desk.edit(action, k_script_context_hero) && action->get_type() == k_script_no_op, "Cancel changed the action.");
	}

	// Texts and players.
	void tell_players()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_set_loss_condition_text);
			auto& panel = fields(dialog);
			auto& players = panel.get<Combo>(IDC_SCRIPT_TARGET);

			// Whose turn it is, and the six colors.
			check(players.count() == 1 + k_max_players, "The global events have other players.");
			check(players.itemText(0) == get_target_name(k_script_player_target_current), "The current player is not the first.");
			choose_item(panel, IDC_SCRIPT_TARGET, player(k_player_green));
			// So a line ends in a text that the player typed.
			type(panel, IDC_SCRIPT_PLAYER_MESSAGE, "Hold the gate.\r\nOr else.");
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_global), "The text for a loss did not change.");
		auto const& text = as<t_editor_script_set_player_message<k_script_set_loss_condition_text>>(reread(*action));

		check(text.get_target() == player(k_player_green) && text.get_text() == "Hold the gate.\nOr else.",
        "Wrong text for a loss.");
		check(action->get_description(desk.map).find("Hold the gate....") != std::string::npos, "The description shows no first line.");
		desk.then([](Dialog& dialog) {
			check(fields(dialog).control(IDC_SCRIPT_PLAYER_MESSAGE).text() == "Hold the gate.\nOr else.", "The text is not shown.");
			choose_kind(dialog, k_script_win);
			choose_item(fields(dialog), IDC_SCRIPT_TARGET, k_script_player_target_opposing);
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_army_and_enemy), "The victory did not change.");
		check(as<t_editor_script_simple_player_action<k_script_win>>(action).get_target() == k_script_player_target_opposing,
        "Another player wins.");
	}

	// Numbers go back into their range when the focus leaves them, and with OK.
	template <t_script_action_type t_type, class t_target>
	void adjust(t_desk& desk, t_target target, i32 maximum, bool permanent = false)
	{
		auto action = nothing();

		desk.then([&](Dialog& dialog) {
			choose_kind(dialog, t_type);
			auto& panel = fields(dialog, dialog_of(t_type));
			auto& amount = panel.get<Edit>(IDC_SCRIPT_ADJUSTMENT);

			check(amount.text() == "1" && amount.limit() == i32(number(maximum).size()), "The amount does not begin with one.");
			choose_item(panel, IDC_SCRIPT_TARGET, target);
			type(panel, IDC_SCRIPT_ADJUSTMENT, "0");
			panel.control(IDC_SCRIPT_TARGET).focus();
			check(amount.text() == "1", "The amount can be 0.");
			type(panel, IDC_SCRIPT_ADJUSTMENT, std::string(number(maximum).size(), '9'));
			panel.control(IDC_SCRIPT_TARGET).focus();
			check(amount.text() == number(maximum), "The most is " + amount.text() + " instead of " + number(maximum) + ".");
			type(panel, IDC_SCRIPT_ADJUSTMENT, "4");
			step(panel, IDC_SCRIPT_ADJUSTMENT_SPIN, 1);
			check(amount.text() == "5", "The arrows did not move the amount.");
			if (permanent)
			{
				check(panel.radio(IDC_SCRIPT_NEXT_BATTLE) == 0, "The effect does not begin with the next battle alone.");
				press(panel, IDC_SCRIPT_PERMANENT);
			}
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_hero_and_enemy), "The amount did not change.");
		auto const& adjustment = as<typename t_editor_script_action_class<t_type>::t_class>(reread(*action));

		check(adjustment.get_adjustment() == 5 && adjustment.get_target() == target, "Wrong amount or target.");
		if constexpr (requires { adjustment.is_permanent(); })
			check(adjustment.is_permanent() == permanent, "Wrong duration.");
		// OK by the Enter key, while the focus is still in the edit.
		desk.then([&](Dialog& dialog) {
			auto& panel = fields(dialog);

			type(panel, IDC_SCRIPT_ADJUSTMENT, "");
			dialog.pressKey({ Key::Enter, 0 });
		});
		check(desk.edit(action, k_script_context_hero_and_enemy), "The amount did not change with the Enter key.");
		check(as<typename t_editor_script_action_class<t_type>::t_class>(action).get_adjustment() == 1, "No amount is not one.");
	}

	void adjust_amounts()
	{
		t_desk desk;

		adjust<k_script_decrease_damage>(desk, k_script_hero_target_opposing_army_any, 99, true);
		adjust<k_script_decrease_max_hit_points>(desk, k_script_hero_target_this, 99, true);
		adjust<k_script_decrease_max_spell_points>(desk, k_script_hero_target_this, 99, true);
		adjust<k_script_decrease_speed>(desk, k_script_hero_target_this, 99, true);
		adjust<k_script_increase_damage>(desk, k_script_hero_target_this, 99);
		adjust<k_script_increase_max_hit_points>(desk, k_script_hero_target_this, 99);
		adjust<k_script_increase_max_spell_points>(desk, k_script_hero_target_this, 99);
		adjust<k_script_increase_speed>(desk, k_script_hero_target_this_army_least_powerful, 99);
		adjust<k_script_decrease_luck>(desk, k_script_stack_target_opposing_army, 20);
		adjust<k_script_decrease_morale>(desk, k_script_stack_target_this_army, 20);
		adjust<k_script_increase_luck>(desk, k_script_stack_target_this, 20);
		adjust<k_script_increase_morale>(desk, k_script_stack_target_opposing_army, 20);
		adjust<k_script_decrease_cur_spell_points>(desk, k_script_hero_target_this, 99);
		adjust<k_script_increase_cur_spell_points>(desk, k_script_hero_target_this_army_any, 99);
		adjust<k_script_increase_cur_movement>(desk, k_script_army_target_opposing, 50);
		adjust<k_script_increase_experience>(desk, k_script_hero_target_this_army_most_powerful, 9999999);
		adjust<k_script_increase_experience_level>(desk, k_script_hero_target_this, 70);
	}

	void teach()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_increase_skill);
			auto& panel = fields(dialog);

			choose_item(panel, IDC_SCRIPT_TARGET, k_script_hero_target_this_army_any);
			choose_item(panel, IDC_SCRIPT_SKILL, k_skill_estates);
			type(panel, IDC_SCRIPT_ADJUSTMENT, "9");
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_adv_object), "The skill did not change.");
		auto const& raised = as<t_editor_script_increase_skill>(reread(*action));

		check(raised.get_skill_type() == k_skill_estates && raised.get_adjustment() == k_skill_mastery_count
        && raised.get_target() == k_script_hero_target_this_army_any, "Another skill rises.");
		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_give_skill);
			auto& panel = fields(dialog);

			check(panel.radio(IDC_MASTERY_BASIC) == k_mastery_basic, "The mastery does not begin with the lowest.");
			choose_item(panel, IDC_SCRIPT_SKILL, k_skill_nobility);
			press(panel, IDC_MASTERY_MASTER);
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_adv_object), "The mastery did not change.");
		auto const& taught = as<t_editor_script_give_skill>(reread(*action));

		check(taught.get_skill_type() == k_skill_nobility && taught.get_mastery() == k_mastery_master, "Another skill is taught.");
		desk.then([](Dialog& dialog) {
			check(fields(dialog).radio(IDC_MASTERY_BASIC) == k_mastery_master, "The mastery is not shown.");
			choose_kind(dialog, k_script_give_spell);
			auto& spells = fields(dialog).get<Combo>(IDC_SCRIPT_SPELL);

			check(spells.text() == get_spell_name(k_spell_bless), "The spells do not begin with Bless.");
			for (i32 i = 0; i < spells.count(); ++i)
				check(is_teachable(t_spell(spells.itemData(i))), "A spell that nobody can learn.");
			choose_item(fields(dialog), IDC_SCRIPT_SPELL, k_spell_haste);
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_adv_object) && as<t_editor_script_give_spell>(reread(*action)).get_spell() == k_spell_haste,
        "Another spell is taught.");
	}

	void give_and_take()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_give_artifacts);
			auto& panel = fields(dialog);
			auto& bag = panel.get<Dialog>(IDD_SCRIPT_ARTIFACT_LIST);

			choose_item(panel, IDC_SCRIPT_TARGET, k_script_stack_target_opposing_army);
			press(dialog, IDOK);
			press(bag, IDC_NEW_BUTTON);
			press(bag, IDC_NEW_BUTTON);
			check(bag.get<List>(IDC_ARTIFACT_LIST).selected() == 1 && !bag.control(IDC_REMOVE_BUTTON).isEnabled()
         && bag.control(IDC_REMOVE_ALL_BUTTON).isEnabled(), "Adding artifacts leaves other buttons than in the original.");
			choose(bag, IDC_ARTIFACT_LIST, 0);
			press(bag, IDC_REMOVE_BUTTON);
			check(bag.get<List>(IDC_ARTIFACT_LIST).count() == 1, "The list of artifacts did not change.");
			press(dialog, IDOK);
		});
		refuses(desk, k_script_action_requires_at_least_one_artifact_str);
		for (auto artifact : { k_artifact_adamantine_shield, k_artifact_adamantine_armor })
			desk.then([artifact](Dialog& dialog) {
				choose_item(dialog, IDC_ARTIFACT_LIST, artifact);
				press(dialog, IDOK);
			});
		check(desk.edit(action, k_script_context_garrison_and_enemy), "No artifact was given.");
		auto const& artifacts = as<t_editor_script_artifact_action<k_script_give_artifacts>>(reread(*action));

		check(artifacts.get_artifact_count() == 1 && artifacts.get_artifact(0).get_type() == k_artifact_adamantine_armor
        && artifacts.get_target() == k_script_stack_target_opposing_army, "Other artifacts were given.");
		// All artifacts go again, and Cancel keeps them.
		desk.then([](Dialog& dialog) {
			auto& bag = fields(dialog).get<Dialog>(IDD_SCRIPT_ARTIFACT_LIST);

			check(bag.get<List>(IDC_ARTIFACT_LIST).itemText(0) == get_artifact_type_name(k_artifact_adamantine_armor),
         "The artifact is not shown.");
			press(bag, IDC_REMOVE_ALL_BUTTON);
			press(dialog, IDCANCEL);
		});
		check(!desk.edit(action, k_script_context_garrison_and_enemy) && artifacts.get_artifact_count() == 1, "Cancel took the artifact.");

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_take_materials);
			auto& panel = fields(dialog);

			press(dialog, IDOK);
			check(panel.control(IDC_SCRIPT_GOLD).hasFocus(), "The gold is not asked for.");
			type(panel, IDC_SCRIPT_GOLD, "9999999");
			type(panel, IDC_SCRIPT_GEMS, "99999");
			type(panel, IDC_SCRIPT_CRYSTAL, "");
			step(panel, IDC_SCRIPT_MERCURY_SPIN, 1);
			step(panel, IDC_SCRIPT_MERCURY_SPIN, 1);
			type(panel, IDC_SCRIPT_ORE, "7");
			press(dialog, IDOK);
		});
		refuses(desk, k_script_action_requires_at_least_one_material_str);
		check(desk.edit(action, k_script_context_owned_object), "No materials were taken.");
		auto const& materials = as<t_editor_script_material_action<k_script_take_materials>>(reread(*action)).get_materials();

		check(materials[k_gold] == 9999999 && materials[k_gems] == 99999 && materials[k_mercury] == 2 && materials[k_ore] == 7
        && !materials[k_wood] && !materials[k_crystal] && !materials[k_sulfur], "Other materials were taken.");

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_take_creatures);
			auto& panel = fields(dialog);

			check(panel.get<Combo>(IDC_CREATURE_TYPE).itemText(panel.get<Combo>(IDC_CREATURE_TYPE).itemWith(k_creature_archangel))
         == get_creature_name(k_creature_archangel, 2, false, false), "The creatures are not named as several.");
			choose_item(panel, IDC_SCRIPT_TARGET, k_script_army_target_garrison);
			choose_item(panel, IDC_CREATURE_TYPE, k_creature_black_dragon);
			type(panel, IDC_CREATURE_QUANTITY, "0");
			panel.control(IDC_CREATURE_TYPE).focus();
			check(panel.control(IDC_CREATURE_QUANTITY).text() == "1", "No creatures can be taken.");
			type(panel, IDC_CREATURE_QUANTITY, "9998");
			step(panel, IDC_SCRIPT_CREATURE_QUANTITY_SPIN, 5);
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_garrison), "No creatures were taken.");
		auto const& creatures = as<t_editor_script_creature_action<k_script_take_creatures>>(reread(*action));

		check(creatures.get_quantity() == 9999 && creatures.get_creature_type() == k_creature_black_dragon
        && creatures.get_target() == k_script_army_target_garrison, "Other creatures were taken.");

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_change_owner);
			auto& owners = fields(dialog).get<Combo>(IDC_SCRIPT_OWNER);

			check(owners.count() == k_player_color_count && owners.text() == get_editor_player_name(k_player_gray),
         "The owners do not begin with nobody.");
			choose_item(fields(dialog), IDC_SCRIPT_OWNER, k_player_purple);
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_garrison)
        && as<t_editor_script_change_owner>(reread(*action)).get_owner_color() == k_player_purple, "Another owner.");
	}

	// The names of the map are offered, and any other is taken.
	void name_things()
	{
		editor_test::t_session session;
		auto& window = session.window;

		editor_test::open_with<t_editor_deletion_marker>(window);
		editor::t_edit_context context(*window.current());
		auto action = nothing();

		check(!context.get_deletion_marker_names().empty(), "The map has no marker.");
		session.player.then([&](Dialog& dialog) {
			choose_kind(dialog, k_script_delete_adv_objects);
			auto& panel = fields(dialog);
			auto& markers = panel.get<Combo>(IDC_SCRIPT_DELETION_MARKER_NAME);

			check(markers.count() == count(context.get_deletion_marker_names()), "Not all markers are offered.");
			choose(panel, IDC_SCRIPT_DELETION_MARKER_NAME, 0);
			press(dialog, IDOK);
		});
		check(editor::edit_action(action, k_script_context_global, context), "The marker was not chosen.");
		auto marker = as<t_editor_script_delete_adv_objects>(reread(*action)).get_marker_name();

		check(context.get_deletion_marker_names().find(marker) != context.get_deletion_marker_names().end(), "Not a marker of the map.");
		session.player.then([&](Dialog& dialog) {
			check(fields(dialog).control(IDC_SCRIPT_DELETION_MARKER_NAME).text() == marker, "The marker is not shown.");
			choose_kind(dialog, k_script_trigger_event);
			check(fields(dialog).get<Combo>(IDC_EVENT_NAME).count() == count(context.get_triggerable_event_names()),
         "Not all events are offered.");
			type(fields(dialog), IDC_EVENT_NAME, "The last stand");
			press(dialog, IDOK);
		});
		check(editor::edit_action(action, k_script_context_global, context), "The event was not named.");
		check(as<t_editor_script_trigger_event>(reread(*action)).get_event_name() == "The last stand", "Another event starts.");
	}

	void build()
	{
		t_desk desk;
		auto action = nothing();
		auto buildings = [&](t_edit_script_context_info const& context, t_town_building building) {
			i32 count = 0;

			desk.then([&, building](Dialog& dialog) {
				choose_kind(dialog, k_script_build_building);
				auto& panel = fields(dialog);

				count = panel.get<Combo>(IDC_SCRIPT_BUILDING).count();
				check(panel.get<Combo>(IDC_SCRIPT_BUILDING).selected() == 0, "The buildings do not begin with the first.");
				choose_item(panel, IDC_SCRIPT_BUILDING, building);
				check(panel.control(IDC_SCRIPT_BUILDING).text() == get_building_name(context.get_town_type(), building),
          "The building has another name.");
				press(dialog, IDOK);
			});
			action = nothing();
			check(editor::edit_action(action, k_script_context_town, context)
         && as<t_editor_script_build_building>(reread(*action)).get_building() == building, "Another building.");
			return count;
		};

		check(buildings(desk.haven, k_building_abbey) != buildings(desk.map, k_building_mage_guild_5),
        "A random town has the buildings of a haven.");
		desk.then([&](Dialog& dialog) {
			choose_kind(dialog, k_script_decrease_population);
			auto& panel = fields(dialog);

			check(panel.get<Combo>(IDC_SCRIPT_DWELLING).count() == 8
         && panel.control(IDC_SCRIPT_DWELLING).text() == get_building_name(k_town_life, k_building_dwelling_1), "Wrong dwellings.");
			choose_item(panel, IDC_SCRIPT_DWELLING, 6);
			type(panel, IDC_SCRIPT_ADJUSTMENT, "0");
			panel.control(IDC_SCRIPT_DWELLING).focus();
			check(panel.control(IDC_SCRIPT_ADJUSTMENT).text() == "1", "Nobody can leave.");
			type(panel, IDC_SCRIPT_ADJUSTMENT, "250");
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_town), "The population did not change.");
		auto const& population = as<t_editor_script_adjust_population<k_script_decrease_population>>(reread(*action));

		check(population.get_dwelling_number() == 6 && population.get_adjustment() == 250, "Another population.");
	}

	// ----------------------------------------------------------------------------------------------------------------

	// The dialog for a condition or a number that opens over the one for the action. The test expressions tries all of them.
	void then_expression(t_desk& desk, i32 id, i32 kind, std::function<void(Dialog& fields)> enter)
	{
		desk.then([=](Dialog& dialog) {
			check(dialog.id() == id, "No dialog for the condition or the number.");
			auto& kinds = dialog.get<Dialog>(id == IDD_CREATE_NUMERIC_EXPRESSION ? IDD_NUMERIC_EXPRESSION_PANE : IDD_BOOLEAN_EXPRESSION_PANE);

			choose_item(kinds, IDC_EXPRESSION_TYPE, kind);
			for (auto* control : kinds.children())
				if (control->kind() == Kind::Panel)
				{
					enter(static_cast<Dialog&>(*control));
					press(dialog, IDOK);
					return;
				}
			check(false, "The kind of condition has no fields.");
		});
	}

	void set_variables()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([&](Dialog& dialog) {
			choose_kind(dialog, k_script_set_numeric_variable);
			auto& panel = fields(dialog);
			auto& names = panel.get<Combo>(IDC_VARIABLE_NAME);

			check(names.count() == 0 && !panel.control(IDC_VARIABLE_EXPRESSION).text().empty(), "The variable does not begin empty.");
			press(dialog, IDOK);
			check(names.hasFocus(), "The name is not asked for.");
			// A name comes into the list as soon as it is there.
			type(panel, IDC_VARIABLE_NAME, "battles won");
			press(panel, IDC_EDIT_VARIABLE_EXPRESSION);
			check(names.count() == 0, "A bad name is in the list.");
			type(panel, IDC_VARIABLE_NAME, "battles_won");
			press(dialog, IDOK);
			check(names.count() == 1 && names.text() == "battles_won", "The name is not in the list.");
		});
		refuses(desk, k_invalid_script_variable_name_str);
		then_expression(desk, IDD_CREATE_NUMERIC_EXPRESSION, k_script_numeric_literal, [](Dialog& number) { type(number, IDC_LITERAL, "12"); });
		check(desk.edit(action, k_script_context_global), "The variable was not set.");
		auto const& set = as<t_editor_script_set_numeric_variable>(reread(*action));

		check(set.get_variable_name() == "battles_won" && set.get_expression().equals(t_editor_script_numeric_literal(12)),
        "Another variable was set.");
		check(desk.map.get_numeric_variable_names().find("battles_won") != desk.map.get_numeric_variable_names().end()
        && desk.map.get_boolean_variable_names().empty(), "The other dialogs do not know the variable.");
		desk.then([](Dialog& dialog) {
			check(fields(dialog).get<Combo>(IDC_VARIABLE_NAME).count() == 1, "The next dialog does not offer the variable.");
			choose_kind(dialog, k_script_set_boolean_variable);
			auto& panel = fields(dialog);

			check(panel.get<Combo>(IDC_VARIABLE_NAME).count() == 0, "A number is offered as a condition.");
			type(panel, IDC_VARIABLE_NAME, "met_gem");
			press(panel, IDC_EDIT_VARIABLE_EXPRESSION);
			press(dialog, IDCANCEL);
		});
		then_expression(desk, IDD_CREATE_BOOLEAN_EXPRESSION, k_script_boolean_variable,
                  [](Dialog& name) { type(name, IDC_VARIABLE_NAME, "met_gem"); });
		check(!desk.edit(action, k_script_context_global), "Cancel changed the variable.");
		check(!desk.map.get_boolean_variable_names().empty(), "The variable is forgotten.");
		// An expression of a map stays when the name changes.
		action = std::make_unique<t_editor_script_set_boolean_variable>("met_gem", std::make_unique<t_editor_script_boolean_variable>("won"));
		desk.then([](Dialog& dialog) {
			check(fields(dialog).control(IDC_VARIABLE_EXPRESSION).text() == t_editor_script_boolean_variable("won").get_description(),
         "The new value is not shown.");
			type(fields(dialog), IDC_VARIABLE_NAME, "met_her");
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_global), "The name did not change.");
		auto const& renamed = as<t_editor_script_set_boolean_variable>(reread(*action));

		check(renamed.get_variable_name() == "met_her" && renamed.get_expression().equals(t_editor_script_boolean_variable("won")),
        "The new value changed.");
	}

	// Makes the action of a dialog that opened over another one a win for a player.
	void then_win(t_desk& desk, t_player_color color)
	{
		desk.then([color](Dialog& dialog) {
			choose_kind(dialog, k_script_win);
			choose_item(fields(dialog), IDC_SCRIPT_TARGET, player(color));
			press(dialog, IDOK);
		});
	}

	bool is_win(t_editor_script_action const& action, t_player_color color)
	{
		return action.equals(t_editor_script_simple_player_action<k_script_win>(
			player(color)));
	}

	void branch()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_question);
			auto& panel = fields(dialog);

			// The game keeps both characters of the end of a line here.
			type(panel, IDC_SCRIPT_QUESTION, "Will you\r\nyield?");
			press(panel, IDC_EDIT_TRUE_SUBACTION);
			check(panel.control(IDC_TRUE_SUBACTION).text().find(get_target_name(player(k_player_red)))
         != std::string::npos, "The action for yes is not shown.");
			press(panel, IDC_EDIT_FALSE_SUBACTION);
			press(dialog, IDOK);
		});
		then_win(desk, k_player_red);
		then_win(desk, k_player_teal);
		check(desk.edit(action, k_script_context_global), "Nothing was asked.");
		auto again = reread(*action);
		auto const& question = as<t_editor_script_question>(again);

		check(question.get_text() == "Will you\r\nyield?" && is_win(question.get_true_subaction(), k_player_red)
        && is_win(question.get_false_subaction(), k_player_teal), "Another question.");

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_conditional);
			auto& panel = fields(dialog);
			auto condition = panel.control(IDC_SCRIPT_CONDITION).text();

			check(!condition.empty(), "The condition is not shown.");
			press(panel, IDC_EDIT_SCRIPT_CONDITION);
			check(panel.control(IDC_SCRIPT_CONDITION).text() == t_editor_script_boolean_variable("met_gem").get_description()
         && panel.control(IDC_SCRIPT_CONDITION).text() != condition, "The new condition is not shown.");
			press(panel, IDC_EDIT_FALSE_SUBACTION);
			press(dialog, IDOK);
		});
		then_expression(desk, IDD_CREATE_BOOLEAN_EXPRESSION, k_script_boolean_variable,
                  [](Dialog& name) { type(name, IDC_VARIABLE_NAME, "met_gem"); });
		then_win(desk, k_player_blue);
		check(desk.edit(action, k_script_context_global), "Nothing depends on the condition.");
		again = reread(*action);
		auto const& conditional = as<t_editor_script_conditional>(again);

		check(conditional.get_condition().equals(t_editor_script_boolean_variable("met_gem"))
        && is_win(conditional.get_false_subaction(), k_player_blue)
        && conditional.get_true_subaction().equals(t_editor_script_sequence()), "Another condition.");
	}

	void order_actions()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([&](Dialog& dialog) {
			choose_kind(dialog, k_script_sequence);
			auto& panel = fields(dialog);
			auto& list = panel.get<List>(IDC_SCRIPT_SUBACTIONS);
			auto usable = [&] { return panel.control(IDC_EDIT_BUTTON).isEnabled() && panel.control(IDC_REMOVE_BUTTON).isEnabled(); };
			auto listed = [&](std::initializer_list<t_player_color> colors) {
				i32 place = 0;

				check(list.count() == i32(colors.size()), "The list has " + number(list.count()) + " actions.");
				for (auto color : colors)
					check(list.itemText(place++).find(get_target_name(player(color)))
           != std::string::npos, "The actions are in another order.");
			};

			check(!usable(), "There is something to edit in an empty list.");
			press(panel, IDC_NEW_BUTTON); // cancelled
			check(list.count() == 0 && !usable(), "A cancelled action is in the list.");
			press(panel, IDC_NEW_BUTTON);
			press(panel, IDC_NEW_BUTTON);
			press(panel, IDC_NEW_BUTTON);
			press(panel, IDC_NEW_BUTTON);
			check(usable() && list.selected() == 3, "The new action is not selected.");
			listed({ k_player_red, k_player_blue, k_player_green, k_player_orange });
			drag(panel, IDC_SCRIPT_SUBACTIONS, 0, 2);
			listed({ k_player_blue, k_player_green, k_player_red, k_player_orange });
			drag(panel, IDC_SCRIPT_SUBACTIONS, 3, 1);
			listed({ k_player_blue, k_player_orange, k_player_green, k_player_red });
			choose(panel, IDC_SCRIPT_SUBACTIONS, 1);
			list.doubleClick();
			listed({ k_player_blue, k_player_purple, k_player_green, k_player_red });
			check(list.selected() == 1, "The edited action is not selected.");
			choose(panel, IDC_SCRIPT_SUBACTIONS, 3);
			dialog.pressKey({ Key::Delete, 0 });
			listed({ k_player_blue, k_player_purple, k_player_green });
			check(list.selected() == 2 && usable(), "The last action is not selected.");
			choose(panel, IDC_SCRIPT_SUBACTIONS, 0);
			press(panel, IDC_REMOVE_BUTTON);
			listed({ k_player_purple, k_player_green });
			check(list.selected() == 0, "The next action is not selected.");
			press(dialog, IDOK);
		});
		desk.then([](Dialog& dialog) { press(dialog, IDCANCEL); });
		for (auto color : { k_player_red, k_player_blue, k_player_green, k_player_orange, k_player_purple })
			then_win(desk, color);
		check(desk.edit(action, k_script_context_global), "Nothing is in order.");
		auto again = reread(*action);
		auto const& sequence = as<t_editor_script_sequence>(again);

		check(sequence.get_subaction_count() == 2 && is_win(sequence.get_subaction(0), k_player_purple)
        && is_win(sequence.get_subaction(1), k_player_green), "The actions have another order than in the list.");
		desk.then([](Dialog& dialog) {
			auto& panel = fields(dialog);

			choose(panel, IDC_SCRIPT_SUBACTIONS, 0);
			press(panel, IDC_REMOVE_BUTTON);
			press(panel, IDC_REMOVE_BUTTON);
			check(!panel.control(IDC_REMOVE_BUTTON).isEnabled() && !panel.control(IDC_EDIT_BUTTON).isEnabled(),
         "There is something to remove in an empty list.");
			press(dialog, IDCANCEL);
		});
		check(!desk.edit(action, k_script_context_global) && sequence.get_subaction_count() == 2, "Cancel removed the actions.");
	}

	void show_message()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_display_text);
			auto& panel = fields(dialog);

			type(panel, IDC_SCRIPT_DISPLAY_TEXT, "Three gems\r\nfor you.");
			press(panel, IDC_NEW_BUTTON);
			press(dialog, IDOK);
		});
		desk.then([](Dialog& dialog) {
			auto& kinds = pane(dialog).get<Combo>(IDC_ACTION_TYPE);

			check(kinds.count() == 30 - 3, "A message goes along with " + number(kinds.count()) + " kinds of actions.");
			for (auto kind : { k_script_win, k_script_question, k_script_sequence, k_script_combat, k_script_display_text,
			                   k_script_set_boolean_variable, k_script_change_owner, k_script_build_building })
				check(kinds.itemWith(kind) == -1, "A message goes along with kind " + number(kind) + ".");
			choose_kind(dialog, k_script_give_materials);
			type(fields(dialog), IDC_SCRIPT_GEMS, "3");
			press(dialog, IDOK);
		});
		// Of the thirty kinds, three are only for towns.
		check(desk.edit(action, k_script_context_army), "Nothing is shown.");
		auto again = reread(*action);
		auto const& message = as<t_editor_script_display_text>(again);

		check(message.get_text() == "Three gems\nfor you." && message.get_subaction_count() == 1
        && message.get_subaction(0).get_type() == k_script_give_materials, "Another message.");
	}

	void fight()
	{
		t_desk desk;
		auto action = nothing();

		desk.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_combat);
			auto& panel = fields(dialog);
			auto& tabs = panel.get<TabStrip>(IDC_SCRIPT_COMBAT_TABS);
			auto& army = panel.get<Dialog>(IDD_SCRIPT_COMBAT_TARGET);
			auto& enemy = panel.get<Dialog>(IDD_SCRIPT_COMBAT_TROOPS);
			auto& outcome = panel.get<Dialog>(IDD_SCRIPT_COMBAT_SUBACTIONS);
			auto& troops = enemy.get<Dialog>(IDD_COMBAT_TROOPS);

			check(tabs.count() == 3 && tabs.tabText(0) == k_script_combat_target_tab_label_str.get(), "Wrong tabs.");
			check(army.isVisible() && !enemy.isVisible() && !outcome.isVisible(), "The battle does not begin with the army.");
			choose_item(army, IDC_SCRIPT_TARGET, k_script_army_target_garrison);
			press(dialog, IDOK);
			choose(panel, IDC_SCRIPT_COMBAT_TABS, 2);
			check(!army.isVisible() && !enemy.isVisible() && outcome.isVisible(), "The outcome is not shown.");
			press(outcome, IDC_EDIT_TRUE_SUBACTION);
			press(outcome, IDC_EDIT_FALSE_SUBACTION);
			choose(panel, IDC_SCRIPT_COMBAT_TABS, 1);
			check(!army.isVisible() && enemy.isVisible() && !outcome.isVisible(), "The enemy is not shown.");
			choose(troops, IDC_ARMY_TROOPS_LIST, 3);
			press(troops, IDC_NEW_EDIT_BUTTON); // no menu: only creatures are allowed
			press(dialog, IDOK);
		});
		refuses(desk, k_script_action_requires_at_least_one_stack_str);
		then_win(desk, k_player_red);
		then_win(desk, k_player_blue);
		desk.then([](Dialog& dialog) {
			check(dialog.id() == IDD_CREATURE_STACK_PROPERTIES, "No dialog for the enemy's creatures.");
			choose_item(dialog, IDC_CREATURE_TYPE, k_creature_black_dragon);
			press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
			type(dialog, IDC_CREATURE_QUANTITY, "12");
			press(dialog, IDOK);
		});
		check(desk.edit(action, k_script_context_garrison_and_visitor), "Nobody fights.");
		auto again = reread(*action);
		auto const& combat = as<t_editor_script_combat>(again);
		auto const* stack = dynamic_cast<t_editor_creature_stack const*>(combat.get_opponents().get_stack(3));

		check(combat.get_target() == k_script_army_target_garrison && stack && stack->get_quantity() == 12
        && stack->get_creature_type() == k_creature_black_dragon && is_win(combat.get_true_subaction(), k_player_red)
        && is_win(combat.get_false_subaction(), k_player_blue), "Another battle.");
		desk.then([](Dialog& dialog) {
			auto& panel = fields(dialog);
			auto& troops = panel.get<Dialog>(IDD_SCRIPT_COMBAT_TROOPS).get<Dialog>(IDD_COMBAT_TROOPS);

			choose(panel, IDC_SCRIPT_COMBAT_TABS, 1);
			press(troops, IDC_REMOVE_ALL_BUTTON);
			press(dialog, IDOK);
			press(dialog, IDCANCEL);
		});
		refuses(desk, k_script_action_requires_at_least_one_stack_str);
		check(!desk.edit(action, k_script_context_garrison_and_visitor), "Cancel changed the battle.");
	}

	// ----------------------------------------------------------------------------------------------------------------

	// Opens the panel for each action of a script and for each inside it, and takes the fields without a change.
	class t_reader : public t_editor_script_action_enumeration_client
	{
	public:
		using t_counts = std::array<i32, k_script_action_type_count>;

		t_reader(editor::t_document const& document, t_counts& counts, i32& empty) : m_map(document), m_counts(counts), m_empty(empty) {}

		void receive(t_editor_script_action const& action, t_script_context where) override
		{
			// Most events of the objects on a map do nothing. One panel for that is enough.
			if (auto* list = dynamic_cast<t_editor_script_sequence const*>(&action); list && list->get_subaction_count() == 0)
				if (m_empty++ > 0)
					return;
			++m_counts[action.get_type()];
			// The map calls the events of a hero those of an army. The Events page of the hero has the right place.
			if (!read(action, where))
				check(where == k_script_context_army && read(action, k_script_context_hero),
          "The panel does not offer what a map has: " + action.get_description(m_map));
			if (auto* list = dynamic_cast<t_editor_script_sequence_base const*>(&action))
				for (i32 i = 0; i < list->get_subaction_count(); ++i)
					receive(list->get_subaction(i), where);
			if (auto* branches = dynamic_cast<t_editor_script_branch_action_base const*>(&action))
			{
				receive(branches->get_true_subaction(), where);
				receive(branches->get_false_subaction(), where);
			}
		}

	private:
		// Whether the place offers the kind of the action and whom it is for.
		bool read(t_editor_script_action const& action, t_script_context where)
		{
			auto shown = editor::action_pane(action, where, m_map);
			Dialog page(IDD_EVENT_SCRIPT);

			editor::place_panel(page, IDC_PANE, *shown);
			check(shown->value()->equals(action), "The panel begins with another action: " + action.get_description(m_map));
			check(shown->apply(), "The panel refuses an action of a map: " + action.get_description(m_map));
			check(shown->value()->equals(action), "The panel changed an action by itself: " + action.get_description(m_map));
			if (shown->get<Combo>(IDC_ACTION_TYPE).selected() == -1)
				return false;
			auto* panel = &panel_of(*shown);

			if (panel->id() == IDD_SCRIPT_COMBAT)
				panel = &panel->get<Dialog>(IDD_SCRIPT_COMBAT_TARGET);
			auto* targets = dynamic_cast<Combo*>(panel->find(IDC_SCRIPT_TARGET));

			return !targets || targets->selected() != -1;
		}

		editor::t_edit_context m_map;
		t_counts& m_counts;
		i32& m_empty;
	};

	void read_installed_scripts()
	{
		editor_test::t_session session;
		t_reader::t_counts counts{};
		i32 empty = 0;
		i32 total = 0;

		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c")
				continue;
			editor::t_document document(editor::open_campaign(entry.path().string()));

			for (i32 position = 0; position < document.campaign().get_map_count(); ++position)
			{
				document.select(position);
				auto const& map = std::as_const(document.map());
				t_reader reader(document, counts, empty);

				enumerate_scripts(reader, map.get_timed_events(), k_script_context_global);
				enumerate_scripts(reader, map.get_triggerable_events(), k_script_context_global);
				enumerate_scripts(reader, map.get_continuous_events(), k_script_context_global);
				enumerate_scripts(reader, map.get_placed_events(), k_script_context_adv_object);
				for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
					if (auto* object = dynamic_cast<t_editor_scriptable_object const*>(&map.get_editor_object(id)))
						object->enumerate_script_actions(reader);
			}
		}
		for (i32 kind = 0; kind < k_script_action_type_count; ++kind)
		{
			std::cout << get_keyword(t_script_action_type(kind)) << ' ' << counts[kind] << (kind % 8 == 7 ? "\n" : "  ");
			total += counts[kind];
		}
		std::cout << '\n' << total << " actions on the installed maps, of " << counts.size() - std::count(counts.begin(), counts.end(), 0)
		          << " kinds, and " << empty << " empty scripts.\n";
		check(total > 0, "The installed maps have no scripts.");
	}

	// The list of events that an Events page shows.
	Dialog& event_list(Page& page)
	{
		for (auto* control : page.children())
			if (control->kind() == Kind::Panel && control->isVisible())
				return static_cast<Dialog&>(*control);
		throw std::runtime_error("The page shows no list of events.");
	}

	// The panel in the dialog of an event.
	Dialog& script_fields(Dialog& sheet)
	{
		return panel_of(editor_test::tab(sheet, IDD_EVENT_SCRIPT).get<Dialog>(IDD_SCRIPT_ACTION_PANE));
	}

	// An event of an installed map: its script changed through Map Properties, saved, read back and undone.
	void change_installed_event()
	{
		editor_test::t_session session;
		auto& window = session.window;
		auto has_message = [](t_editor_triggerable_event const& event) { return event.get_script().get_type() == k_script_display_text; };

		// The first map with an event that begins with a message.
		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c" || window.current())
				continue;
			auto campaign = editor::open_campaign(entry.path().string());

			for (i32 position = 0; position < campaign->get_map_count() && !window.current(); ++position)
			{
				auto const& events = std::as_const(*campaign).get_map(campaign->get_map_id(position)).get_triggerable_events();

				if (std::any_of(events.begin(), events.end(), has_message))
				{
					std::cout << "Editing an event of " << entry.path().filename().string() << ", scenario " << position + 1 << '\n';
					window.open(entry.path().string());
					window.show_scenario(position);
				}
			}
		}
		check(window.current(), "No installed map has such an event.");
		auto& document = *window.current();
		auto place = [&] {
			auto const& events = std::as_const(document.map()).get_triggerable_events();

			return i32(std::find_if(events.begin(), events.end(), has_message) - events.begin());
		}();
		auto script_of = [&](editor::t_document const& from) -> t_editor_script_action const& {
			return std::as_const(from.map()).get_triggerable_events()[place].get_script();
		};
		auto original = script_of(document).clone();

		session.player.then([&](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_MAP_PROPERTIES_EVENTS);

			choose(page, IDC_EVENT_CATEGORY, 1);
			choose(event_list(page), IDC_EVENT_LIST, place);
			press(event_list(page), IDC_EDIT_BUTTON);
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& event) {
			auto& panel = script_fields(event);

			type(panel, IDC_SCRIPT_DISPLAY_TEXT, "Beware of the editor.");
			press(panel, IDC_NEW_BUTTON);
			press(event, IDOK);
		});
		session.player.then([](Dialog& dialog) {
			choose_kind(dialog, k_script_give_materials);
			type(fields(dialog), IDC_SCRIPT_WOOD, "30");
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES) && session.player.isDone(), "The map's dialog did not open.");
		auto const again = editor_test::reread(document);
		auto const& script = dynamic_cast<t_editor_script_display_text const&>(script_of(*again));
		i32 const count = dynamic_cast<t_editor_script_display_text const&>(*original).get_subaction_count();

		check(script.get_text() == "Beware of the editor." && script.get_subaction_count() == count + 1
        && script.get_subaction(count).get_type() == k_script_give_materials, "The map lost the script.");
		check(window.command(ID_EDIT_UNDO) && script_of(document).equals(*original) && !window.hasChanges(),
        "The script could not be undone.");
	}

	// The scripts of a town know its buildings.
	void change_installed_town()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::open_with<t_editor_town>(window);
		auto script_of = [&](editor::t_document const& from) -> t_editor_script_action const& {
			return editor_test::object_of<t_editor_town>(from, id).get_built_in_event(0).get_script();
		};
		auto original = script_of(*window.current()).clone();
		auto const town = editor_test::object_of<t_editor_town>(*window.current(), id).get_type();
		auto building = k_building_none;

		session.player.then([](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_TOWN_EVENTS);

			choose(event_list(page), IDC_EVENT_LIST, 0);
			press(event_list(page), IDC_EDIT_BUTTON);
			press(dialog, IDOK);
		});
		session.player.then([&](Dialog& event) {
			auto& pane = editor_test::tab(event, IDD_EVENT_SCRIPT).get<Dialog>(IDD_SCRIPT_ACTION_PANE);

			choose_item(pane, IDC_ACTION_TYPE, k_script_build_building);
			auto& buildings = panel_of(pane).get<Combo>(IDC_SCRIPT_BUILDING);

			// The last one belongs to this kind of town alone.
			choose(panel_of(pane), IDC_SCRIPT_BUILDING, buildings.count() - 1);
			building = t_town_building(buildings.selectedData(k_building_none));
			check(building >= k_building_seminary && buildings.text() == get_building_name(town, building),
         "The script does not know the town.");
			press(event, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The town's dialog did not open.");
		check(script_of(*editor_test::reread(*window.current())).equals(t_editor_script_build_building(building)),
        "The town lost the script.");
		check(window.command(ID_EDIT_UNDO) && script_of(*window.current()).equals(*original) && !window.hasChanges(),
        "The town's script could not be undone.");
	}
}

static editor_test::t_test const test("actions", [] {
	make_every_kind();
	change_kinds();
	tell_players();
	adjust_amounts();
	teach();
	give_and_take();
	name_things();
	build();
	set_variables();
	branch();
	order_actions();
	show_message();
	fight();
	read_installed_scripts();
	change_installed_event();
	change_installed_town();
});
