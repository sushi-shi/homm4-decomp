// The dialogs of heroes, armies, creatures, towns and garrisons where they check, limit and keep what the player enters.
#include "precompiled.h"

#include "editor_test.h"

#include <algorithm>
#include <iostream>

#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "default_heroes.h"
#include "edit_context.h"
#include "edit_object.h"
#include "editor_adv_spell_artifact.h"
#include "editor_army.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_town.h"
#include "enum_operators.h"
#include "hero_class_properties.h"
#include "inventory.h"
#include "map_size.h"
#include "objects.h"
#include "portrait_ids.h"
#include "replace_keywords.h"
#include "skill_properties.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;
	using editor_test::tab;

	// The dialogs without the window, for an object that is on no map.
	struct t_bench
	{
		editor_test::t_session session;
		Script& player = session.player;
		editor::t_document document{ std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1) };
		editor::t_edit_context context{ document };
	};

	bool same_portrait(Page& general, i32 portrait_id)
	{
		return general.get<Picture>(IDC_PORTRAIT).image().pixels == editor::portrait_picture(portrait_id).pixels;
	}

	// The portraits of the class and gender, and the texts that come with them.
	void edit_portrait()
	{
		t_bench bench;
		t_editor_hero hero(k_hero_class_knight, k_gender_female);
		auto const portraits = get_portrait_ids(k_hero_class_knight, false);
		auto const name_of = [](i32 portrait_id) { return get_default_name(get_default_biography_id_from_portrait_id(portrait_id)); };

		check(portraits.size() > 3, "There are too few portraits.");
		bench.player.then([&](Dialog& dialog) {
			auto& general = tab(dialog, IDD_HERO_PROPERTIES);
			auto& spin = general.get<Spin>(IDC_PORTRAIT_SPIN);
			auto& genders = general.get<Combo>(IDC_GENDER);

			check(same_portrait(general, -1) && !spin.isEnabled() && general.control(IDC_NAME).text() == k_unknown_str.get(),
         "A hero of the game's choice has a portrait.");
			check(general.get<Edit>(IDC_NAME).isReadOnly() && general.control(IDC_NAME).isEnabled()
         && general.get<Edit>(IDC_BIOGRAPHY).isReadOnly() && general.control(IDC_BIOGRAPHY).isEnabled(),
         "The texts that come with the portrait can be typed in, or cannot be read.");
			press(general, IDC_CUSTOM_PORTRAIT);
			check(same_portrait(general, portraits[0]) && general.control(IDC_NAME).text() == name_of(portraits[0]), "Wrong first portrait.");
			check(spin.stepAfter(10) == 1, "The portraits go by faster and faster.");
			step(general, IDC_PORTRAIT_SPIN, 1);
			step(general, IDC_PORTRAIT_SPIN, 1);
			check(same_portrait(general, portraits[2]) && general.control(IDC_NAME).text() == name_of(portraits[2]), "Wrong third portrait.");
			choose(general, IDC_GENDER, genders.itemWith(k_gender_female));
			check(same_portrait(general, portraits[2]), "The same gender again brought another portrait.");
			choose(general, IDC_GENDER, genders.itemWith(k_gender_male));
			check(same_portrait(general, get_portrait_ids(k_hero_class_knight, true)[0]), "The other gender has the same portrait.");
			choose(general, IDC_GENDER, genders.itemWith(k_gender_unknown));
			check(same_portrait(general, -1) && !general.get<Button>(IDC_CUSTOM_PORTRAIT).check()
         && !general.control(IDC_CUSTOM_PORTRAIT).isEnabled(), "A hero of any gender has a portrait.");
			choose(general, IDC_GENDER, genders.itemWith(k_gender_female));
			press(general, IDC_CUSTOM_PORTRAIT);
			step(general, IDC_PORTRAIT_SPIN, 1);
			press(dialog, IDOK);
		});
		check(editor::edit_hero(hero, bench.context) && hero.get_portrait_id() == portraits[1] && hero.get_name().empty(),
        "The hero has another portrait.");
	}

	// OK waits for a name and a biography of more than blanks. An empty one, typed and deleted again, is none.
	void edit_hero_texts()
	{
		t_bench bench;
		t_editor_hero hero(k_hero_class_knight, k_gender_female);

		hero.set_biography("Born at sea.\r\nNever at home.");
		bench.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_HERO_PROPERTIES);
			auto& ok = dialog.control(IDOK);

			press(general, IDC_CUSTOM_HERO_NAME);
			check(!ok.isEnabled() && general.control(IDC_NAME).text().empty() && general.control(IDC_NAME).hasFocus(),
         "The new name does not wait for the player.");
			type(general, IDC_NAME, "  ");
			check(!ok.isEnabled(), "A name of blanks was accepted.");
			type(general, IDC_NAME, "Emilia");
			check(ok.isEnabled(), "OK does not take the name.");
			type(general, IDC_NAME, "");
			check(ok.isEnabled(), "OK does not take the empty name.");
			type(general, IDC_NAME, " ");
			press(general, IDC_CUSTOM_HERO_NAME);
			check(ok.isEnabled() && general.control(IDC_NAME).text() == k_unknown_str.get(), "The game's name does not show.");
			press(general, IDC_CUSTOM_HERO_NAME);
			type(general, IDC_NAME, "Emilia");
			press(general, IDC_CUSTOM_BIOGRAPHY);
			press(general, IDC_CUSTOM_BIOGRAPHY);
			check(!ok.isEnabled(), "OK does not wait for the biography.");
			press(dialog, IDCANCEL);
		});
		check(!editor::edit_hero(hero, bench.context) && hero.get_name().empty() && !hero.get_biography().empty(), "Cancel changed the hero.");
		bench.player.then([](Dialog& dialog) {
			for (auto* page : dynamic_cast<Sheet&>(dialog).pages())
				turnToPage(dialog, page->id());
			press(dialog, IDOK);
		});
		check(!editor::edit_hero(hero, bench.context) && hero.get_biography() == "Born at sea.\r\nNever at home.",
        "Looking at a hero changed the biography.");
	}

	// The rows of the open menu, with a "*" for the mark.
	std::vector<std::string> menu_rows(Desktop& desktop)
	{
		std::vector<std::string> rows;

		check(desktop.contextMenu(), "No menu opened.");
		for (auto const& item : desktop.contextMenu()->items())
			rows.push_back((item.checked ? "*" : "") + item.text);
		return rows;
	}

	// A class that can learn more of one of its skills without a new one.
	std::pair<t_hero_class, t_skill> find_free_step()
	{
		for (t_hero_class type = k_hero_class_knight; type < k_hero_class_basic_count; enum_incr(type))
		{
			auto const& skills = get_starting_skills(type);

			for (auto const& skill : skills)
			{
				auto const& needed = get_requirements(t_skill(skill.type, t_skill_mastery(skill.mastery + 1)));

				if (std::all_of(needed.begin(), needed.end(), [&](t_skill const& need) {
						return std::any_of(skills.begin(), skills.end(), [&](t_skill const& has) {
							return has.type == need.type && has.mastery >= need.mastery;
						});
					}))
					return { type, skill };
			}
		}
		throw std::runtime_error("Every step needs another skill.");
	}

	void edit_skills()
	{
		t_bench bench;
		auto const [hero_class, start] = find_free_step();
		auto const next = t_skill_mastery(start.mastery + 1);
		t_editor_hero hero(hero_class, k_gender_female);
		std::vector<std::string> const masteries = { k_edit_hero_mastery_menu_basic_str, k_edit_hero_mastery_menu_advanced_str,
		                                             k_edit_hero_mastery_menu_expert_str, k_edit_hero_mastery_menu_master_str,
		                                             k_edit_hero_mastery_menu_grandmaster_str };

		std::cout << "Learning " << get_name(t_skill(start.type, next)) << " as " << get_class_name(hero_class) << '\n';
		bench.player.then([&, start = start](Dialog& dialog) {
			auto& skills = tab(dialog, IDD_HERO_SKILLS);
			auto& list = skills.get<List>(IDC_HERO_SKILLS);

			check(!list.isEnabled() && !skills.control(IDC_EXP_LEVEL).isEnabled() && skills.control(IDC_EXP_LEVEL).text() == "1",
         "The skills of the class can be changed.");
			press(skills, IDC_CUSTOM_EXP_LEVEL);
			check(skills.control(IDC_EXP_LEVEL).hasFocus(), "The level does not wait for the player.");
			type(skills, IDC_EXP_LEVEL, "99");
			press(skills, IDC_CUSTOM_HERO_SKILLS);
			check(skills.control(IDC_EXP_LEVEL).text() == std::to_string(k_maximum_hero_level), "The level was not limited.");
			check(skills.control(IDC_NEW_BUTTON).isEnabled() && !skills.control(IDC_EDIT_BUTTON).isEnabled(), "Wrong buttons.");
			choose(skills, IDC_HERO_SKILLS, list.itemWith(start.type));
			check(skills.control(IDC_EDIT_BUTTON).isEnabled() && !skills.control(IDC_REMOVE_BUTTON).isEnabled(),
         "A skill of the class can be removed.");
			press(skills, IDC_EDIT_BUTTON);
			check(list.itemText(list.itemWith(start.type)) == get_name(t_skill(start.type, next))
         && list.selectedData(k_skill_none) == start.type, "The menu did not change the mastery.");
			check(!skills.control(IDC_REMOVE_ALL_BUTTON).isEnabled(), "Remove All wants to take a skill of the class.");
			list.doubleClick();
			press(skills, IDC_NEW_BUTTON);
			check(list.itemWith(k_skill_offense) >= 0 && list.selectedData(k_skill_none) == k_skill_offense, "The new skill is not there.");
			dialog.pressKey({ Key::Delete, 0 });
			check(list.itemWith(k_skill_offense) >= 0, "Delete works without the focus.");
			list.focus();
			dialog.pressKey({ Key::Delete, 0 });
			check(list.itemWith(k_skill_offense) == -1 && list.selected() == -1, "The Delete key left the skill.");
			// Retail bug: the buttons of the skill that is gone stay.
			check(skills.control(IDC_EDIT_BUTTON).isEnabled() && skills.control(IDC_REMOVE_BUTTON).isEnabled(), "Wrong buttons without a skill.");
			press(skills, IDC_EDIT_BUTTON);
			press(skills, IDC_REMOVE_BUTTON);
			check(list.itemWith(start.type) >= 0, "The buttons did something without a skill.");
			press(dialog, IDOK);
		});
		bench.player.thenDesktop([&](Desktop& desktop) {
			auto expected = std::vector(masteries.begin() + start.mastery, masteries.end());

			expected[0] = "*" + expected[0];
			check(menu_rows(desktop) == expected, "Wrong menu of the masteries.");
			desktop.chooseFromContextMenu(ID_MASTERY_BASIC + i32(next));
		});
		bench.player.thenDesktop([&](Desktop& desktop) {
			check(menu_rows(desktop)[1] == "*" + masteries[next], "The menu marks the wrong mastery.");
			desktop.chooseFromContextMenu(0);
		});
		bench.player.then([](Dialog& dialog) {
			auto& list = dialog.get<List>(IDC_SELECT_SKILL_SKILLS);

			check(dialog.id() == IDD_SELECT_SKILL && dialog.radio(IDC_SELECT_SKILL_BASIC) == k_mastery_basic && list.selected() == -1
         && !dialog.control(IDOK).isEnabled(), "The choice of a skill begins with one.");
			check(list.itemText(list.itemWith(k_skill_offense))
         == replace_keywords(k_secondary_skill_fmt_str, "%primary", get_name(get_primary_skill(k_skill_offense)), "%secondary",
                             get_name(k_skill_offense)), "A secondary skill has no primary skill in front.");
			choose(dialog, IDC_SELECT_SKILL_SKILLS, list.itemWith(k_skill_offense));
			press(dialog, IDOK);
		});
		check(editor::edit_hero(hero, bench.context) && hero.get_level() == k_maximum_hero_level && hero.get_skills()
        && (*hero.get_skills())[start.type] == next && bench.player.isDone(), "The hero has other skills.");

		// Retail bug: another class takes the skills only if the player sees them.
		for (bool looks : { false, true })
		{
			t_editor_hero other = hero;

			bench.player.then([looks](Dialog& dialog) {
				auto& general = tab(dialog, IDD_HERO_PROPERTIES);

				choose(general, IDC_HERO_CLASS, general.get<Combo>(IDC_HERO_CLASS).itemWith(k_random_hero_class));
				check(general.control(IDC_ACTUAL_CLASS).text() == k_unknown_str.get(), "The class still shows.");
				if (looks)
					check(!tab(dialog, IDD_HERO_SKILLS).control(IDC_CUSTOM_HERO_SKILLS).isEnabled(), "A hero of any class has skills.");
				press(dialog, IDOK);
			});
			check(editor::edit_hero(other, bench.context) && (other.get_skills() == nullptr) == looks, "Wrong skills without a class.");
			// Such a hero can be opened again.
			bench.player.then([](Dialog& dialog) {
				tab(dialog, IDD_HERO_SKILLS);
				press(dialog, IDOK);
			});
			check(!editor::edit_hero(other, bench.context), "Looking at a hero of any class changed the skills.");
		}
	}

	void edit_equipment()
	{
		t_bench bench;
		t_editor_hero hero(k_hero_class_knight, k_gender_female);
		auto const has_slots = [](t_artifact_slot wanted) {
			return [wanted](Dialog& dialog) {
				auto& list = dialog.get<List>(IDC_ARTIFACT_LIST);

				for (i32 i = 0; i < list.count(); ++i)
					if (get_slot(t_artifact_type(list.itemData(i))) == wanted)
					{
						choose(dialog, IDC_ARTIFACT_LIST, i);
						press(dialog, IDOK);
						return;
					}
				throw std::runtime_error("There is no such artifact.");
			};
		};

		bench.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_HERO_ARTIFACTS);
			auto& list = page.get<List>(IDC_EQUIPPED_ARTIFACTS);
			i32 const right = list.itemWith(k_artifact_slot_right_hand);
			i32 const left = list.itemWith(k_artifact_slot_left_hand);

			check(list.tabStops() == std::vector<i32>{ 70 }, "The artifacts are not below one another.");
			check(list.itemText(right).ends_with("\t" + k_empty_slot_str.get()), "An empty slot has another text.");
			choose(page, IDC_EQUIPPED_ARTIFACTS, right);
			press(page, IDC_NEW_EDIT_BUTTON);
			check(page.control(IDC_REMOVE_BUTTON).isEnabled() && page.control(IDC_REMOVE_ALL_BUTTON).isEnabled(), "The weapon is not there.");
			choose(page, IDC_EQUIPPED_ARTIFACTS, left);
			check(!page.control(IDC_NEW_EDIT_BUTTON).isEnabled(), "The hero has a third hand.");
			choose(page, IDC_EQUIPPED_ARTIFACTS, right);
			dialog.pressKey({ Key::Delete, 0 });
			check(list.itemText(right).ends_with("\t" + k_empty_slot_str.get()) && list.selected() == right
         && !page.control(IDC_REMOVE_ALL_BUTTON).isEnabled(), "The Delete key left the weapon.");
			choose(page, IDC_EQUIPPED_ARTIFACTS, left);
			press(page, IDC_NEW_EDIT_BUTTON);

			auto& bag = page.get<Dialog>(IDD_HERO_BACKPACK);
			auto& artifacts = bag.get<List>(IDC_ARTIFACT_LIST);

			press(bag, IDC_NEW_BUTTON);
			// Retail bug: Remove hears nothing of the new artifact.
			check(artifacts.selected() == 0 && !bag.control(IDC_REMOVE_BUTTON).isEnabled() && bag.control(IDC_REMOVE_ALL_BUTTON).isEnabled(),
         "Remove was enabled by itself.");
			choose(bag, IDC_ARTIFACT_LIST, 0);
			check(bag.control(IDC_REMOVE_BUTTON).isEnabled(), "Remove does not work.");
			press(dialog, IDOK);
		});
		bench.player.then(has_slots(k_artifact_slot_both_hands));
		bench.player.then(has_slots(k_artifact_slot_left_hand));
		bench.player.then(has_slots(k_artifact_slot_both_hands));
		check(editor::edit_hero(hero, bench.context) && !hero.get_artifact(k_artifact_slot_right_hand)
        && hero.get_artifact(k_artifact_slot_left_hand) && hero.get_artifact_count() == 1, "The hero has other artifacts.");
	}

	void edit_bonuses()
	{
		t_bench bench;
		t_editor_hero hero(k_hero_class_knight, k_gender_female);

		bench.player.then([](Dialog& dialog) {
			auto& bonuses = tab(dialog, IDD_HERO_BONUSES);

			// Two digits are never too many. So the limit shows only for what the player cannot type.
			bonuses.control(IDC_DAMAGE_BONUS).focus();
			bonuses.control(IDC_DAMAGE_BONUS).setText("150");
			type(bonuses, IDC_HIT_POINT_BONUS, "7");
			check(bonuses.control(IDC_DAMAGE_BONUS).text() == std::to_string(k_maximum_hero_bonus), "The bonus was not limited.");
			step(bonuses, IDC_SPEED_BONUS_SPIN, 3);
			press(dialog, IDOK);
		});
		check(editor::edit_hero(hero, bench.context) && hero.get_bonus(t_editor_hero::k_bonus_attack) == k_maximum_hero_bonus
        && hero.get_bonus(t_editor_hero::k_bonus_defense) == 7 && hero.get_bonus(t_editor_hero::k_bonus_speed) == 3
        && hero.get_bonus(t_editor_hero::k_bonus_spell_points) == 0, "The hero has other bonuses.");
	}

	void edit_creatures()
	{
		t_bench bench;
		t_editor_creature_stack stack;

		stack.set_creature_type(k_creature_air_elemental);
		stack.set_quantity(20);
		bench.player.then([](Dialog& dialog) {
			check(dialog.control(IDC_CREATURE_QUANTITY).text() == "20", "Wrong quantity.");
			press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
			check(dialog.control(IDC_CREATURE_QUANTITY).text().empty() && !dialog.control(IDC_CREATURE_QUANTITY_SPIN).isEnabled(),
         "The game's quantity has a number.");
			press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
			check(dialog.control(IDC_CREATURE_QUANTITY).text() == "1" && dialog.control(IDC_CREATURE_QUANTITY).hasFocus(),
         "The new quantity does not wait for the player.");
			type(dialog, IDC_CREATURE_QUANTITY, "99999");
			dialog.control(IDC_CREATURE_TYPE).focus();
			check(dialog.control(IDC_CREATURE_QUANTITY).text() == "32767", "The quantity was not limited.");
			type(dialog, IDC_CREATURE_QUANTITY, "");
			dialog.control(IDC_CREATURE_TYPE).focus();
			check(dialog.control(IDC_CREATURE_QUANTITY).text() == "1", "A stack can have no creatures.");
			type(dialog, IDC_CREATURE_QUANTITY, "33");
			press(dialog, IDOK);
		});
		check(editor::edit_creature_stack(stack) && stack.get_quantity() == 33, "The stack has another quantity.");
		bench.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(!editor::edit_creature_stack(stack), "OK changed the stack.");
	}

	// An army needs a stack or a ship.
	void edit_army()
	{
		editor_test::t_session session;
		auto& window = session.window;

		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_FILE_NEW), "There is no new map.");
		i32 const middle = window.current()->map().get_size() / 2;
		i32 const id = editor::place_object(*window.current(), std::make_unique<t_editor_army>(), { middle, middle, 0 });

		window.view().select(id);
		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_ARMY_PROPERTIES);
			auto& troops = general.get<Dialog>(IDD_ARMY_TROOPS);
			auto& ok = dialog.control(IDOK);
			i32 const ship = general.get<Combo>(IDC_SHIP_ALIGNMENT).itemWith(k_town_life);

			press(troops, IDC_REMOVE_ALL_BUTTON);
			check(!ok.isEnabled(), "An army of nobody was accepted.");
			choose(general, IDC_SHIP_ALIGNMENT, ship);
			check(ok.isEnabled(), "An empty ship is not accepted.");
			choose(general, IDC_SHIP_ALIGNMENT, 0);
			check(!ok.isEnabled(), "The ship is gone, and nobody is left.");
			choose(troops, IDC_ARMY_TROOPS_LIST, 1);
			press(troops, IDC_NEW_EDIT_BUTTON);
			check(ok.isEnabled(), "OK does not take the new stack.");
			choose(troops, IDC_ARMY_TROOPS_LIST, 1);
			dialog.pressKey({ Key::Delete, 0 });
			check(!ok.isEnabled(), "The last stack is gone.");
			choose(general, IDC_SHIP_ALIGNMENT, ship);
			choose(general, IDC_OWNER, general.get<Combo>(IDC_OWNER).itemWith(k_player_teal));
			press(general, IDC_GIVE_STARTING_TROOPS);
			press(dialog, IDOK);
		});
		session.player.thenDesktop([](Desktop& desktop) { desktop.chooseFromContextMenu(ID_NEW_CREATURE_STACK); });
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The army's dialog did not open.");
		auto const again = editor_test::reread(*window.current());
		auto const& army = editor_test::object_of<t_editor_army>(*again, id);

		check(army.get_troops().is_empty() && army.get_boat_type() == k_town_life, "The empty ship did not come back.");
		check(army.get_owner() == k_player_teal && army.get_add_start_creatures(), "The army has another owner, or no starting troops.");

		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_ARMY_PROPERTIES);
			i32 const ship = general.get<Combo>(IDC_SHIP_ALIGNMENT).selected();

			check(dialog.control(IDOK).isEnabled(), "OK is disabled for an empty ship.");
			choose(general, IDC_SHIP_ALIGNMENT, 0);
			check(!dialog.control(IDOK).isEnabled(), "The empty ship became an army of nobody.");
			choose(general, IDC_SHIP_ALIGNMENT, ship);
			check(dialog.control(IDOK).isEnabled(), "The empty ship is not accepted any more.");
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_EDIT_PROPERTIES) && window.command(ID_EDIT_UNDO)
        && !editor_test::object_of<t_editor_army>(*window.current(), id).get_troops().is_empty(), "Undo left the army without troops.");
	}

	void edit_town()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new<t_editor_town>(session);
		auto const name = [&] { return editor_test::object_of<t_editor_town>(*window.current(), id).get_given_name(); };

		// Custom, but nothing typed: no name.
		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_TOWN_PROPERTIES);

			press(general, IDC_CUSTOM_TOWN_NAME);
			check(dialog.control(IDOK).isEnabled() && general.control(IDC_NAME).hasFocus() && general.control(IDC_NAME).text().empty(),
         "A name that nobody typed was asked for.");
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && name().empty(), "The town got a name.");
		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_TOWN_PROPERTIES);
			auto& ok = dialog.control(IDOK);

			press(general, IDC_CUSTOM_TOWN_NAME);
			type(general, IDC_NAME, " \t ");
			check(!ok.isEnabled(), "A name of blanks was accepted.");
			press(general, IDC_CUSTOM_TOWN_NAME);
			check(ok.isEnabled() && general.control(IDC_NAME).text() == k_unknown_str.get(), "The game's name is not accepted.");
			press(general, IDC_CUSTOM_TOWN_NAME);
			check(!ok.isEnabled() && general.control(IDC_NAME).text() == " \t ", "The name of blanks is not back.");
			type(general, IDC_NAME, "");
			check(!ok.isEnabled(), "An empty name was accepted.");
			type(general, IDC_NAME, "Steadwick");
			check(ok.isEnabled(), "OK does not take the name.");
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && name() == "Steadwick", "The town has another name.");
		check(editor_test::object_of<t_editor_town>(*editor_test::reread(*window.current()), id).get_given_name() == "Steadwick",
        "The file has another name.");
		check(window.command(ID_EDIT_UNDO) && name().empty(), "Undo left the name.");
	}

	// The troops are kept when the player turns the page, and else come back as they were.
	void edit_garrison()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new<t_editor_ownable_garrisoned_adv_object>(session);

		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_OWNABLE_GARRISON_PROPERTIES);
			auto& troops = general.get<Dialog>(IDD_GARRISON_TROOPS);
			auto& list = troops.get<List>(IDC_ARMY_TROOPS_LIST);
			auto const toggle_twice = [&] {
				press(general, IDC_CUSTOM_GARRISON);
				check(!list.isUsable() && list.itemText(0) == k_empty_slot_str.get(), "A garrison of the game's choice shows troops.");
				press(general, IDC_CUSTOM_GARRISON);
			};

			if (!general.get<Button>(IDC_CUSTOM_GARRISON).check())
				press(general, IDC_CUSTOM_GARRISON);
			auto const before = list.itemText(0);

			choose(troops, IDC_ARMY_TROOPS_LIST, 0);
			press(troops, IDC_NEW_EDIT_BUTTON);
			check(list.itemText(0) != before, "There is no new stack.");
			toggle_twice();
			check(list.itemText(0) == before, "The new stack came back.");
			choose(troops, IDC_ARMY_TROOPS_LIST, 0);
			press(troops, IDC_NEW_EDIT_BUTTON);
			turnToPage(dialog, IDD_GARRISON_EVENTS);
			turnToPage(dialog, IDD_OWNABLE_GARRISON_PROPERTIES);
			toggle_twice();
			check(list.itemText(0) != before, "Another page lost the new stack.");
			press(dialog, IDOK);
		});
		for (i32 i = 0; i < 2; ++i)
		{
			session.player.thenDesktop([](Desktop& desktop) { desktop.chooseFromContextMenu(ID_NEW_CREATURE_STACK); });
			session.player.then([](Dialog& dialog) {
				press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
				type(dialog, IDC_CREATURE_QUANTITY, "77");
				press(dialog, IDOK);
			});
		}
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The garrison's dialog did not open.");
		auto const again = editor_test::reread(*window.current());
		auto const& object = editor_test::object_of<t_editor_ownable_garrisoned_adv_object>(*again, id);

		check(object.has_garrison() && object.get_garrison().get_stack(0), "The garrison lost its stack.");
		check(window.command(ID_EDIT_UNDO), "Nothing to undo.");
	}

	// The game chooses the kind of a random town, or that of a player's.
	void edit_random_town()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new<t_editor_random_town>(session);
		auto const town = [&]() -> t_editor_random_town const& {
			return editor_test::object_of<t_editor_random_town>(*window.current(), id);
		};

		check(town().get_link_type() == k_link_none, "The new town has the kind of a player already.");
		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_TOWN_PROPERTIES);

			check(!general.control(IDC_LINK_PLAYER_COLOR).isEnabled() && general.control(IDC_ALIGNMENT).text() == k_unknown_str.get(),
         "The town has a kind.");
			press(general, IDC_LINK_TOWN_TO_PLAYER);
			choose(general, IDC_LINK_PLAYER_COLOR, general.get<Combo>(IDC_LINK_PLAYER_COLOR).itemWith(k_player_green));
			choose(general, IDC_OWNER, general.get<Combo>(IDC_OWNER).itemWith(k_player_red));
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES), "The town's dialog did not open.");
		auto const again = editor_test::reread(*window.current());
		auto const& saved = editor_test::object_of<t_editor_random_town>(*again, id);

		check(saved.get_link_type() == k_link_player && saved.get_linked_player() == k_player_green && saved.get_owner() == k_player_red,
        "The town has the kind of another player.");
		// The priority alone is a change too.
		session.player.then([](Dialog& dialog) {
			check(tab(dialog, IDD_TOWN_PROPERTIES).get<Combo>(IDC_LINK_PLAYER_COLOR).selectedData(-1) == k_player_green, "Wrong player.");
			choose(tab(dialog, IDD_AI_DATA_PROPERTY_PAGE), IDC_AI_IMPORTANCE, k_ai_importance_vital);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && town().get_ai_importance() == k_ai_importance_vital, "The town has another priority.");
		check(window.command(ID_EDIT_UNDO) && town().get_ai_importance() == k_ai_importance_normal
        && town().get_link_type() == k_link_player, "Undo took more than the priority.");
		window.view().select(id);
		session.player.then([](Dialog& dialog) {
			press(tab(dialog, IDD_TOWN_PROPERTIES), IDC_LINK_TOWN_TO_PLAYER);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && town().get_link_type() == k_link_none, "The town keeps the kind of the player.");
	}

	// A garrison that nobody owns, such as that of a gate.
	void edit_plain_garrison()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new(session, [](t_editor_adv_object const& object) {
			return dynamic_cast<t_editor_garrisoned_adv_object const*>(&object)
			       && !dynamic_cast<t_editor_ownable_garrisoned_adv_object const*>(&object);
		});
		auto const custom = [&] { return editor_test::object_of<t_editor_garrisoned_adv_object>(*window.current(), id).has_garrison(); };
		bool const before = custom();

		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_GARRISON_PROPERTIES);

			check(!general.find(IDC_OWNER) && dynamic_cast<Sheet&>(dialog).pages().size() == 2, "The garrison has an owner.");
			press(general, IDC_CUSTOM_GARRISON);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && custom() != before, "The garrison did not change.");
		check(editor_test::object_of<t_editor_garrisoned_adv_object>(*editor_test::reread(*window.current()), id).has_garrison() != before,
        "The file has the old garrison.");
		check(window.command(ID_EDIT_UNDO) && custom() == before, "Undo left the garrison.");
	}

	void edit_scroll()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new<t_editor_adv_spell_artifact>(session);
		auto const spell = [&] { return editor_test::object_of<t_editor_adv_spell_artifact>(*window.current(), id).get_spell(); };
		auto const before = spell();
		t_spell after = before;

		session.player.then([&](Dialog& dialog) {
			auto& spells = dialog.get<List>(IDC_SPELLS);

			check(dialog.id() == IDD_SELECT_SPELL && spells.selectedData(-1) == before, "The dialog does not begin with the scroll's spell.");
			choose(dialog, IDC_SPELLS, spells.selected() + 1);
			after = t_spell(spells.selectedData(-1));
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && spell() == after && after != before, "The scroll has another spell.");
		check(editor_test::object_of<t_editor_adv_spell_artifact>(*editor_test::reread(*window.current()), id).get_spell() == after,
        "The file has another spell.");
		check(window.command(ID_EDIT_UNDO) && spell() == before, "Undo left the spell.");
	}

	// Creating a hero accepts one without a change, and changing one does not.
	void create_heroes()
	{
		t_bench bench;

		bench.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		auto hero = editor::create_hero(bench.context);

		check(hero && hero->get_class() == k_random_hero_class, "The new hero was not accepted.");
		bench.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(!editor::edit_hero(*hero, bench.context), "OK changed the hero.");
		bench.player.then([](Dialog& dialog) { press(dialog, IDCANCEL); });
		check(!editor::create_hero(bench.context), "Cancel gave a hero.");
	}
}

static editor_test::t_test const test("object_fixes", [] {
	edit_portrait();
	edit_hero_texts();
	edit_skills();
	edit_equipment();
	edit_bonuses();
	edit_creatures();
	edit_army();
	edit_town();
	edit_random_town();
	edit_garrison();
	edit_plain_garrison();
	edit_scroll();
	create_heroes();
});
