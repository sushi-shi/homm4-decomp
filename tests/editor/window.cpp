// Exercise the real commands with a scripted player, then paint a map with
// the same renderer and window as the editor. All writes go under the test root.
#include "precompiled.h"

#include "editor_test.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "adv_object_palette_metagroup.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette.h"
#include "campaign_io.h"
#include "objects.h"
#include "default_heroes.h"
#include "dialogs/WindowPainter.h"
#include "editor_army.h"
#include "editor_army_troops.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_team_list.h"
#include "editor_town.h"
#include "inventory.h"
#include "map_size.h"
#include "platform/file.h"
#include "spell_ai_importance_map.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;
	using editor_test::check;
	using editor_test::tab;

	i32 find_text(ItemControl const& list, std::string const& text)
	{
		for (i32 i = 0; i < list.count(); ++i)
			if (list.itemText(i) == text)
				return i;
		throw std::runtime_error("Missing in the list: " + text);
	}

	t_level_map_point_2d exercise_brush(editor::t_editor_window& window)
	{
		auto& view = window.view();
		auto& options = window.contents()->get<Dialog>(IDD_TERRAIN_TOOL);
		auto area = view.client();
		Point middle{ area.width / 2, area.height / 2 };
		auto tile = [&](t_level_map_point_2d pos) -> auto const& { return window.current()->map().get_const_tile(pos); };

		check(window.state(ID_TOOLS_TERRAIN_TOOL).checked && options.isVisible(), "Terrain choices did not open.");
		press(options, IDC_MEDIUM_BRUSH);
		view.movePointer(middle, true);
		auto start = view.brush_position();

		check(start.has_value(), "The brush missed the map.");
		auto original = tile(*start).get_terrain();
		t_terrain_type first = original == k_terrain_dirt ? k_terrain_rough : k_terrain_dirt;

		choose(options, IDC_TERRAIN_TYPE, 2 * first);
		view.pressButton(MouseButton::Left);
		view.movePointer({ middle.x + 120, middle.y + 40 }, true);
		auto end = view.brush_position();

		view.releaseButton(MouseButton::Left);
		check(end && *start != *end, "Dragging the brush did not move it.");
		check(tile(*start).get_terrain() == first && tile(*end).get_terrain() == first, "A stroke missed its end.");
		check(tile(*end + t_map_point_2d(1, 1)).get_terrain() == first, "Medium brush did not cover two tiles.");
		check(window.command(ID_EDIT_UNDO) && tile(*start).get_terrain() == original && tile(*end).get_terrain() == original,
        "One stroke should be one change.");
		check(window.command(ID_EDIT_REDO) && tile(*start).get_terrain() == first, "Redo lost a terrain change.");
		check(window.command(ID_TOOLS_ROAD_TOOL), "Could not switch to roads.");
		press(options, IDC_SMALL_BRUSH);
		choose(options, IDC_TERRAIN_TYPE, k_road_dirt);
		view.movePointer(middle, true);
		auto road = *view.brush_position();

		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_road_type() == k_road_dirt, "Road did not take.");
		check(window.command(ID_TOOLS_ROCK_TERRAIN_TOOL), "Could not switch to rock.");
		choose(options, IDC_TERRAIN_TYPE, k_rock_cave);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_rock_terrain_type() == k_rock_cave, "Cave wall did not take.");
		choose(options, IDC_TERRAIN_TYPE, k_rock_none);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		check(tile(road).get_rock_terrain_type() == k_rock_none, "Rock eraser failed.");
		check(window.command(ID_TOOLS_ROAD_TOOL) && options.get<Combo>(IDC_TERRAIN_TYPE).selected() == k_road_dirt,
        "Tool switch lost the road type.");
		check(window.command(ID_TOOLS_ELEVATION_TOOL), "Could not switch to elevation.");
		auto& sliders = window.contents()->get<Dialog>(IDD_ELEVATION_TOOL);

		check(sliders.isVisible() && !options.isVisible(), "Both tool panels are visible.");
		auto center = *view.vertex_at_pointer();
		auto height = [&] { return window.current()->map().get_const_tile_vertex(center).get_height(); };
		i32 start_height = height();

		view.pressButton(MouseButton::Left);
		view.movePointer({ middle.x, middle.y - 16 }, true);
		view.movePointer({ middle.x, middle.y - 32 }, true);
		view.releaseButton(MouseButton::Left);
		check(height() == start_height + 32, "Elevation drifted away from the mouse.");
		check(window.command(ID_EDIT_UNDO) && height() == start_height, "Undo lost the original height.");
		check(window.command(ID_EDIT_REDO) && height() == start_height + 32, "Redo lost a height change.");
		check(window.command(ID_TOOLS_SELECTION_TOOL) && !options.isVisible() && !view.brush_position(),
        "Selection left a brush active.");
		return road;
	}

	void exercise_players(editor::t_editor_window& window, Script& player, t_editor_adv_object const& town,
                       t_level_map_point_2d pos)
	{
		auto& doc = *window.current();
		auto& map = doc.map();

		for (auto color : { k_player_red, k_player_blue })
		{
			auto copy = editor::copy_object(town);

			editor::set_owner(*copy, color);
			pos += t_map_point_2d(0, 7);
			check(editor::place_object(doc, std::move(copy), pos) >= 0, "Could not add a player town.");
		}
		check(map.get_player_count() == 2, "Two towns should add two players.");
		player.then([](Dialog& dialog) {
			auto& teams = tab(dialog, IDD_MAP_PROPERTIES_TEAMS);

			press(teams, IDC_ENABLE_TEAMS);
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES) && !map.has_player_teams(), "Cancel changed the teams.");
		player.then([](Dialog& dialog) {
			auto& players = tab(dialog, IDD_MAP_PROPERTIES_PLAYER);

			if (!players.get<Button>(IDC_HAS_MAX_LEVEL).check())
				press(players, IDC_HAS_MAX_LEVEL);
			type(players, IDC_MAX_LEVEL, "17");
			choose(players, IDC_AI_IMPORTANCE, k_ai_importance_vital);
			choose(players, IDC_CHOICE_PLAYER, 1);
			choose(players, IDC_CHOICE_PLAYER, 0);
			check(players.control(IDC_MAX_LEVEL).text() == "17", "Switching players lost the hero level cap.");
			auto& teams = tab(dialog, IDD_MAP_PROPERTIES_TEAMS);

			press(teams, IDC_ENABLE_TEAMS);
			check(teams.radio(IDC_TEAM_COUNT_1) == 0, "The two players should have one team.");
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES), "The player pages did not open.");
		auto const& red = map.get_player_info(k_player_red);

		check(red.has_max_level() && red.get_max_level() == 17 && red.get_ai_importance() == k_ai_importance_vital,
        "Player settings were lost.");
		check(map.has_player_teams() && map.get_teams().size() == 1, "The alliance was not applied.");
		check(window.command(ID_EDIT_UNDO) && !doc.map().has_player_teams(), "Undo left the players allied.");
		check(window.command(ID_EDIT_UNDO) && window.command(ID_EDIT_UNDO), "Could not undo the two towns.");
		check(!doc.map().get_player_count(), "Undo left players without towns.");
	}

	void add_hero(Script& player)
	{
		player.thenDesktop([](Desktop& desktop) {
			check(desktop.contextMenu() && desktop.contextMenu()->items().size() == 2, "Missing New Stack menu.");
			desktop.chooseFromContextMenu(ID_NEW_HERO);
		});
		player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_HERO_PROPERTIES);

			choose(general, IDC_HERO_CLASS, general.get<Combo>(IDC_HERO_CLASS).itemWith(k_hero_class_knight));
			choose(general, IDC_GENDER, general.get<Combo>(IDC_GENDER).itemWith(k_gender_female));
			press(general, IDC_CUSTOM_PORTRAIT);
			check(general.get<Picture>(IDC_PORTRAIT).image().pixels != editor::portrait_picture(-1).pixels, "No portrait.");
			step(general, IDC_PORTRAIT_SPIN, 1);
			press(general, IDC_CUSTOM_HERO_NAME);
			type(general, IDC_NAME, "Warden");
			press(general, IDC_CUSTOM_BIOGRAPHY);
			type(general, IDC_BIOGRAPHY, "At the castle gate.");
			auto& skills = tab(dialog, IDD_HERO_SKILLS);

			check(skills.get<List>(IDC_HERO_SKILLS).count() > 0, "The hero lost the starting skills.");
			press(skills, IDC_CUSTOM_EXP_LEVEL);
			type(skills, IDC_EXP_LEVEL, "18");
			press(skills, IDC_CUSTOM_HERO_SKILLS);
			press(skills, IDC_NEW_BUTTON);
			auto& list = skills.get<List>(IDC_HERO_SKILLS);

			check(list.itemWith(k_skill_estates) >= 0 && list.itemWith(k_skill_nobility) >= 0,
         "Adding a secondary skill did not add its prerequisite.");
			choose(skills, IDC_HERO_SKILLS, list.itemWith(k_skill_nobility));
			press(skills, IDC_REMOVE_BUTTON);
			check(list.itemWith(k_skill_estates) == -1, "Removing a primary skill left its dependent skill.");
			press(skills, IDC_NEW_BUTTON);
			auto& equipment = tab(dialog, IDD_HERO_ARTIFACTS);

			choose(equipment, IDC_EQUIPPED_ARTIFACTS, k_artifact_slot_torso);
			press(equipment, IDC_NEW_EDIT_BUTTON);
			auto& spells = tab(dialog, IDD_HERO_SPELLS);

			toggle(spells, IDC_HERO_SPELLS, 0);
			auto& bonuses = tab(dialog, IDD_HERO_BONUSES);

			type(bonuses, IDC_DAMAGE_BONUS, "9");
			type(bonuses, IDC_SPEED_BONUS, "4");
			auto& ai = tab(dialog, IDD_AI_DATA_PROPERTY_PAGE);

			choose(ai, IDC_AI_IMPORTANCE, k_ai_importance_vital);
			press(dialog, IDOK);
		});
		for (i32 i = 0; i < 2; ++i)
			player.then([](Dialog& dialog) {
				auto& list = dialog.get<List>(IDC_SELECT_SKILL_SKILLS);

				choose(dialog, IDC_SELECT_SKILL_SKILLS, list.itemWith(k_skill_estates));
				press(dialog, IDC_SELECT_SKILL_BASIC + i32(k_mastery_advanced));
				press(dialog, IDOK);
			});
		player.then([](Dialog& dialog) {
			auto& list = dialog.get<List>(IDC_ARTIFACT_LIST);

			choose(dialog, IDC_ARTIFACT_LIST, list.itemWith(k_artifact_adamantine_armor));
			press(dialog, IDOK);
		});
	}

	void check_hero(t_editor_army_troops const& troops)
	{
		auto* hero = dynamic_cast<t_editor_hero const*>(troops.get_stack(3));

		check(hero && hero->get_name() == "Warden" && hero->get_class() == k_hero_class_knight &&
        hero->get_portrait_id() != -1 && hero->get_gender() == k_gender_female, "Wrong hero or portrait.");
		check(hero->get_biography() == "At the castle gate." && hero->get_level() == 18 && hero->get_skills() &&
        (*hero->get_skills())[k_skill_estates] == k_mastery_advanced, "Wrong hero details.");
		auto* armor = hero->get_artifact(k_artifact_slot_torso);

		check(armor && armor->get_type() == k_artifact_adamantine_armor, "The hero did not equip the armor.");
		check(hero->get_spells().count() == 1 && hero->get_bonus(t_editor_hero::k_bonus_attack) == 9 &&
        hero->get_bonus(t_editor_hero::k_bonus_speed) == 4 && hero->get_ai_importance() == k_ai_importance_vital,
        "Wrong spell, bonuses or AI priority.");
	}

	void assign_priorities(Dialog& dialog)
	{
		auto& page = tab(dialog, IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE);
		auto& list = page.get<List>(IDC_AI_IMPORTANCE_LIST);

		check(!page.text().starts_with('%') && list.count() == 0 && !page.control(IDC_EDIT_BUTTON).isEnabled(),
        "New map had assigned artifact priorities.");
		press(page, IDC_ADD_AI_IMPORTANCE);
		check(list.count() == 1 && list.selected() == 0, "New priority wasn't selected.");
		press(page, IDC_EDIT_BUTTON);
		press(page, IDC_ADD_AI_IMPORTANCE);
		press(page, IDC_ADD_AI_IMPORTANCE);
		press(page, IDC_ADD_AI_IMPORTANCE);
		check(list.count() == 3, "Cancelling a spell added an entry.");
	}

	void select_priorities(Script& player)
	{
		auto add = [&](t_artifact_type type, i32 priority) {
			player.then([=](Dialog& dialog) {
				auto& list = dialog.get<List>(IDC_ARTIFACT_LIST);

				check(dialog.id() == IDD_ARTIFACT_AI_IMPORTANCE && list.itemWith(type) >= 0, "Missing priority item.");
				if (type != k_artifact_adamantine_shield)
					check(list.itemWith(k_artifact_adamantine_shield) < 0, "Priority could be assigned twice.");
				choose(dialog, IDC_ARTIFACT_LIST, list.itemWith(type));
				choose(dialog, IDC_AI_IMPORTANCE, priority);
				press(dialog, IDOK);
			});
		};
		add(k_artifact_adamantine_shield, 0);
		player.thenDesktop([](Desktop& desktop) { desktop.chooseFromContextMenu(ID_AI_IMPORTANCE_VITAL); });
		for (auto type : { k_artifact_scroll, k_artifact_parchment })
		{
			add(type, type == k_artifact_scroll ? 1 : 0);
			player.then([](Dialog& dialog) {
				auto& list = dialog.get<List>(IDC_SPELLS);

				check(list.itemWith(k_spell_bless) >= 0, "The scroll and parchment share an exclusion.");
				choose(dialog, IDC_SPELLS, list.itemWith(k_spell_bless));
				press(dialog, IDOK);
			});
		}
		add(k_artifact_scroll, 0);
		player.then([](Dialog& dialog) {
			check(dialog.get<List>(IDC_SPELLS).itemWith(k_spell_bless) < 0, "Duplicate scroll spell.");
			press(dialog, IDCANCEL);
		});
	}

	void check_priorities(t_editor_adventure_map const& map)
	{
		check(map.get_artifact_ai_importance_map().at(k_artifact_adamantine_shield) == k_ai_importance_vital
        && map.get_scroll_ai_importance_map().at(k_spell_bless) == k_ai_importance_vital
        && map.get_parchment_ai_importance_map().at(k_spell_bless) == k_ai_importance_high,
        "Lost artifact priorities.");
	}

	struct t_restrictions
	{
		i32 hero = -1;
		i32 spell = -1;
		i32 skill = -1;
		i32 artifact = -1;
		i32 incoming = -1;
		i32 outgoing = -1;
		bool allowed_in = false;
		bool allowed_out = false;

		void customize(Dialog& dialog)
		{
			auto& sheet = dynamic_cast<Sheet&>(dialog);
			i32 index = 0;

			for (auto* page : sheet.pages())
			{
				if (page->id() != IDD_MAP_PROPERTIES_ALLOWED)
					continue;
				sheet.setActivePage(*page);
				Desktop::current().refresh();
				check(!page->text().starts_with('%'), "Untranslated restriction title.");
				auto& list = page->get<CheckList>(IDC_ALLOWED_LIST);

				check(list.count() > 5 && !list.isItemEnabled(0), "Default restriction was editable.");
				press(*page, IDC_CUSTOM_ALLOWED);
				if (index == 0)
				{
					// Leave exactly one hero of the first portrait's class and gender.
					auto id = [&](i32 row) { return get_default_biography_id_from_portrait_id(list.itemData(row)); };
					auto first = id(0);
					i32 left = -1;

					for (i32 row = 0; row < list.count(); ++row)
					{
						if (!list.check(row) || id(row) < 0 || get_default_hero_class(id(row)) != get_default_hero_class(first)
          || get_default_is_male(id(row)) != get_default_is_male(first))
							continue;
						if (list.isItemEnabled(row))
						{
							toggle(*page, IDC_ALLOWED_LIST, row);
							hero = list.itemData(row);
						}
						else
							left = row;
					}
					check(hero >= 0 && left >= 0 && list.check(left), "The last hero could be excluded.");
				}
				else
				{
					auto& id = index == 1 ? spell : index == 2 ? skill : artifact;
					i32 row = 0;

					while (row < list.count() && !list.check(row))
						++row;
					check(row < list.count(), "No checked map choice.");
					id = list.itemData(row);
					toggle(*page, IDC_ALLOWED_LIST, row);
				}
				++index;
			}
			check(index == 4, "Missing a restriction list.");
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS);
			auto& in = page.get<CheckList>(IDC_CARRYOVER_IN_ARTIFACTS);
			auto& out = page.get<CheckList>(IDC_CARRYOVER_OUT_ARTIFACTS);

			incoming = in.itemData(0);
			outgoing = out.itemData(1);
			toggle(page, IDC_CARRYOVER_IN_ARTIFACTS, 0);
			toggle(page, IDC_CARRYOVER_OUT_ARTIFACTS, 1);
			allowed_in = in.check(0) != 0;
			allowed_out = out.check(1) != 0;
		}

		void check_map(t_editor_adventure_map const& map) const
		{
			check(map.get_allowed_heroes_customized() && !map.get_allowed_heroes()[hero], "Lost a hero restriction.");
			check(map.get_allowed_spells_customized() && !map.get_allowed_spells()[spell], "Lost a spell restriction.");
			check(map.get_allowed_skills_customized() && !map.get_allowed_skills()[skill], "Lost a skill restriction.");
			check(map.get_allowed_artifacts_customized() && !map.get_allowed_artifacts()[artifact], "Lost an artifact restriction.");
			check(map.get_carryover_in_artifacts()[incoming] == allowed_in && map.get_carryover_out_artifacts()[outgoing] == allowed_out,
         "Changed the artifacts that cross scenario boundaries.");
		}
	};

	void customize_buildings(Dialog& dialog)
	{
		auto& page = tab(dialog, IDD_TOWN_BUILDINGS);
		auto& tree = page.get<Tree>(IDC_BUILDING_TREE);
		auto building = [&](t_town_building kind) -> Tree::Item* {
			for (auto* item : tree.itemsInSight())
				if (item->data == kind)
					return item;
			throw std::runtime_error("Missing building " + std::to_string(kind));
		};

		check(!tree.isUsable(), "Editing standard town buildings was possible.");
		press(page, IDC_CUSTOM_BUILDINGS);
		check(tree.isUsable() && !page.control(IDC_HAS_FORT).isUsable(), "Fort remained editable.");
		auto* fort = building(k_building_fort);
		auto* citadel = building(k_building_citadel);
		auto* castle = building(k_building_castle);

		tree.select(castle);
		tree.press({ Key::Space, 0 });
		check(fort->check == 1 && citadel->check == 1 && castle->check == 1, "Castle lost its prerequisites.");
		tree.toggle(fort);
		check(fort->check == 2 && !citadel->check && !castle->check, "A castle remained without a fort.");
		tree.toggle(castle);
		tree.toggle(building(k_building_dwelling_3));
		tree.toggle(building(k_building_dwelling_4));
		check(!building(k_building_dwelling_3)->check, "Mutually exclusive dwellings were both built.");
	}

	void customize_school(Dialog& dialog)
	{
		auto& page = tab(dialog, IDD_TOWN_SKILLS);
		auto& list = page.get<CheckList>(IDC_TOWN_SKILLS);

		check(!list.isUsable() && list.count() > 5, "Town school has no choice of skills.");
		press(page, IDC_CUSTOM_SKILLS);
		for (i32 i = 0; i < 4; ++i)
			toggle(page, IDC_TOWN_SKILLS, i);
		check(!list.isItemEnabled(4), "School can teach more than four skills.");
		toggle(page, IDC_TOWN_SKILLS, 0);
		check(list.check(0) == 2 && list.isItemEnabled(4), "School did not release a skill slot.");
		toggle(page, IDC_TOWN_SKILLS, 4);
	}

	void customize_guild(Dialog& dialog)
	{
		auto& page = tab(dialog, IDD_TOWN_SPELLS);
		auto& required = page.get<CheckList>(IDC_REQUIRED_SPELLS);
		auto& allowed = page.get<CheckList>(IDC_POTENTIAL_SPELLS);

		check(allowed.count() > 3 && allowed.count() == required.count(), "Missing first-level spells.");
		toggle(page, IDC_REQUIRED_SPELLS, 0);
		toggle(page, IDC_POTENTIAL_SPELLS, 0);
		check(!required.check(0) && !allowed.check(0), "Forbidden spell is required.");
		for (i32 i = 0; i < 3; ++i)
			toggle(page, IDC_REQUIRED_SPELLS, i);
		check(allowed.check(0) && !required.isItemEnabled(3), "Inconsistent mage guild requirements.");
		for (i32 row = 3; row < allowed.count(); ++row)
			toggle(page, IDC_POTENTIAL_SPELLS, row);
		check(!allowed.isItemEnabled(0), "Can forbid all the spells.");
		choose(page, IDC_MAGE_GUILD_BUILDING, 1);
		choose(page, IDC_SPELL_LEVEL, 4);
		check(required.count() >= 2, "Missing fifth-level library spells.");
		toggle(page, IDC_REQUIRED_SPELLS, 1);
		check(!required.isItemEnabled(0), "Library can teach too many fifth-level spells.");
		choose(page, IDC_MAGE_GUILD_BUILDING, 0);
		choose(page, IDC_SPELL_LEVEL, 0);
		check(required.check(2) && !allowed.check(3), "Changing spell levels lost a change.");
	}

	void check_town_upgrades(t_editor_town_base const& town)
	{
		auto const* states = town.get_buildings();

		check(states && (*states)[k_building_fort] == t_editor_town_base::k_building_built &&
        (*states)[k_building_castle] == t_editor_town_base::k_building_built &&
        (*states)[k_building_dwelling_3] == t_editor_town_base::k_building_not_built &&
        (*states)[k_building_dwelling_4] == t_editor_town_base::k_building_built, "Wrong town buildings.");
		check(town.has_custom_skills() && town.get_required_skills().count() == 4 &&
        (town.get_allowed_skills() & town.get_required_skills()) == town.get_required_skills(), "Wrong town school.");
		auto const& fixed = dynamic_cast<t_editor_town const&>(town);

		check(fixed.get_required_spells().count() == 4 &&
        (fixed.get_potential_spells() & fixed.get_required_spells()) == fixed.get_required_spells(), "Wrong guild spells.");
	}

	void exercise_town(editor::t_editor_window& window, Script& player, i32 id)
	{
		auto& view = window.view();
		auto& doc = *window.current();
		auto check_town = [&]() -> t_editor_town_base const& {
			auto const& map = doc.map();

			return dynamic_cast<t_editor_town_base const&>(map.get_editor_object(id));
		};
		auto name = check_town().get_given_name();
		auto owner = check_town().get_owner();

		player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_TOWN_PROPERTIES);

			choose(page, IDC_OWNER, 1);
			if (!page.get<Button>(IDC_CUSTOM_TOWN_NAME).check())
				press(page, IDC_CUSTOM_TOWN_NAME);
			type(page, IDC_NAME, "The north gate");
			if (!page.get<Button>(IDC_CUSTOM_TOWN_GARRISON).check())
				press(page, IDC_CUSTOM_TOWN_GARRISON);
			auto& troops = page.get<Dialog>(IDD_TOWN_TROOPS);

			choose(troops, IDC_ARMY_TROOPS_LIST, 2);
			press(troops, IDC_NEW_EDIT_BUTTON);
			choose(troops, IDC_ARMY_TROOPS_LIST, 3);
			press(troops, IDC_NEW_EDIT_BUTTON);
			press(troops, IDC_NEW_EDIT_BUTTON);
			customize_buildings(dialog);
			customize_school(dialog);
			customize_guild(dialog);
			auto& ai = tab(dialog, IDD_AI_DATA_PROPERTY_PAGE);

			choose(ai, IDC_AI_IMPORTANCE, k_ai_importance_high);
			press(dialog, IDOK);
		});
		player.thenDesktop([](Desktop& desktop) { desktop.chooseFromContextMenu(ID_NEW_CREATURE_STACK); });
		player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_CREATURE_STACK_PROPERTIES, "No creature dialog.");
			choose(dialog, IDC_CREATURE_TYPE, 2);
			press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
			type(dialog, IDC_CREATURE_QUANTITY, "38");
			press(dialog.get<Dialog>(IDD_ARTIFACT_BACKPACK), IDC_NEW_BUTTON);
			press(dialog, IDOK);
		});
		player.then([](Dialog& dialog) {
			auto& list = dialog.get<List>(IDC_ARTIFACT_LIST);

			check(list.count() > 0, "Empty artifact list.");
			choose(dialog, IDC_ARTIFACT_LIST, list.itemWith(k_artifact_adamantine_armor));
			press(dialog, IDOK);
		});
		add_hero(player);
		player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_HERO_PROPERTIES);

			check(general.control(IDC_NAME).text() == "Warden", "Hero did not reopen.");
			choose(general, IDC_HERO_CLASS, general.get<Combo>(IDC_HERO_CLASS).itemWith(k_hero_class_priest));
			type(general, IDC_NAME, "Cancelled");
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_EDIT_PROPERTIES), "The town properties command failed.");
		auto const& town = check_town();

		check(town.get_given_name() == "The north gate" && town.get_owner() == k_player_red &&
        town.get_ai_importance() == k_ai_importance_high, "The town did not keep its name, owner and priority.");
		check(town.get_garrison(), "No custom garrison.");
		check_hero(*town.get_garrison());
		check_town_upgrades(town);
		std::stringbuf saved;

		editor::write_campaign(saved, doc.campaign(), "Guard.h4c");
		editor::t_document reopened(editor::read_campaign(saved, "Guard.h4c"));
		auto const& map = std::as_const(reopened.map());
		auto const& restored = dynamic_cast<t_editor_town_base const&>(map.get_editor_object(map.get_first_object_id()));

		check(restored.get_garrison(), "Saved campaign lost the town garrison.");
		check_hero(*restored.get_garrison());
		check_town_upgrades(restored);
		auto stack = dynamic_cast<t_editor_creature_stack const*>(town.get_garrison()->get_stack(2));

		check(stack && stack->get_quantity() == 38 && stack->get_artifact_count() == 1, "The garrison changed.");
		check(doc.map().is_player_present(k_player_red), "A player was not added for the town.");
		player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_TOWN_PROPERTIES);

			type(page, IDC_NAME, "Cancelled");
			press(dialog, IDCANCEL);
		});
		Desktop::current().pressKey({ Key::Enter, 0 });
		check(check_town().get_given_name() == "The north gate", "Cancel renamed a town.");
		check(window.command(ID_EDIT_UNDO) && check_town().get_given_name() == name && check_town().get_owner() == owner,
        "Undo did not restore the town.");
		view.select(id);
	}

	void exercise_army(editor::t_editor_window& window, Script& player, t_level_map_point_2d pos)
	{
		auto& doc = *window.current();
		i32 id = editor::place_object(doc, std::make_unique<t_editor_army>(), pos);

		window.view().select(id);
		player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_ARMY_PROPERTIES);
			auto& patrol = page.get<Dialog>(IDD_PATROL_INFO);

			press(patrol, IDC_CUSTOM_PATROL);
			press(patrol, IDC_PATROL_WANDER);
			patrol.get<Gauge>(IDC_PATROL_RADIUS_SLIDER).slide(11);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES), "No army properties.");
		auto const& map = doc.map();
		auto const& army = dynamic_cast<t_editor_army const&>(map.get_editor_object(id));
		auto* patrol = army.get_patrol_info();

		check(patrol && patrol->get_type() == t_editor_patrol_info::k_type_wander && patrol->get_radius() == 11,
        "Patrol settings did not reach the army.");
		check(window.command(ID_EDIT_UNDO) && window.command(ID_EDIT_UNDO), "Unable to undo the army.");
	}

	void exercise_palettes(editor::t_editor_window& window, Script& player, t_level_map_point_2d pos)
	{
		t_adv_object_palette_metagroup palettes;

		check(editor::load_palettes(palettes), "The game did not supply object palettes.");
		i32 objects = 0;
		auto& doc = *window.current();
		std::unique_ptr<t_editor_adv_object> first;

		for (i32 group = 0; group < palettes.get_group_count(); ++group)
		{
			auto& sets = palettes.get_group(group);

			std::cout << sets.get_name() << "  ";
			for (i32 index = 0; index < sets.get_palette_count(); ++index)
			{
				auto& palette = sets.get_palette(index);

				for (i32 i = 0; i < palette.get_object_count(); ++i)
				{
					auto& object = palette.get_object(i);

					if (!first)
						first = editor::copy_object(object);
					++objects;
				}
			}
		}
		std::cout << objects << " objects\n";
		check(first && objects, "There are no objects for the editor.");
		exercise_players(window, player, *first, pos);
		exercise_army(window, player, pos);
		auto name = first->get_name();
		std::cout << "Placing " << name << '\n';
		i32 id = editor::place_object(doc, std::move(first), pos);

		check(id >= 0 && doc.map().get_editor_object(id).get_name() == name, "Could not place the palette object.");
		auto other = pos + t_map_point_2d(3, 0);

		check(editor::move_object(doc, id, other) && doc.map().get_object_pos(id) == other, "Object did not move.");
		window.view().select(id);
		check(window.command(ID_EDIT_DELETE), "Could not delete the moved object.");
		check(window.command(ID_EDIT_UNDO) && doc.map().get_object_pos(id) == other, "Undo lost a deleted object.");
		check(window.command(ID_EDIT_UNDO) && doc.map().get_object_pos(id) == pos, "Undo did not put the object back.");
		check(window.command(ID_EDIT_UNDO), "Could not undo placement.");

		auto& area = dynamic_cast<editor::t_work_area&>(*window.contents());
		auto& grid = *area.palettes.get_active_window();
		auto& view = window.view();
		auto middle = Point{ view.client().width / 2, view.client().height / 2 };

		check(grid.client().height > 0 && area.palettes.isVisible(), "The palette did not open.");
		grid.movePointer({ 20, 20 }, true);
		grid.pressButton(MouseButton::Left);
		grid.releaseButton(MouseButton::Left);
		check(view.holding(), "No object attached to the pointer.");
		view.movePointer(middle, true);
		check(view.drop_allowed(), "An object picked from the palette cannot be placed.");
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		i32 picked = view.selected();

		check(picked != -1 && doc.map().get_editor_object(picked).get_name() == name, "Wrong object dropped.");
		exercise_town(window, player, picked);
		check(window.command(ID_EDIT_COPY) && window.command(ID_EDIT_PASTE), "Copy and paste failed.");
		check(view.selected() != picked && view.selected() >= 0, "Paste did not create an object.");
		auto pasted = view.selected();
		auto& types = window.boxes().find_box();

		types.choose(find_text(types, name));
		check(view.selected() == picked, "The box did not go to the first object of the type.");
		check(window.command(ID_EDIT_FIND_PREVIOUS) && view.selected() == pasted, "Find Previous did not wrap.");
		check(window.command(ID_EDIT_FIND_NEXT) && view.selected() == picked, "Find Next missed a matching object.");
		Desktop::current().pressKey({ Key::Delete, 0 });
		check(view.selected() == -1 && window.command(ID_EDIT_UNDO), "Could not delete the selection with the keyboard.");
		view.select(picked);
		check(window.command(ID_EDIT_CUT) && view.selected() == -1, "Cut left an active selection.");
		check(window.command(ID_EDIT_UNDO) && window.command(ID_EDIT_UNDO) && window.command(ID_EDIT_UNDO),
        "Couldn't undo cut, paste and placement.");
	}

	void exercise_obstacles(editor::t_editor_window& window)
	{
		auto& view = window.view();
		auto& panel = window.contents()->get<Dialog>(IDD_OBSTACLE_TOOL);

		check(window.command(ID_TOOLS_FOREST_MOUNTAIN_TOOL) && panel.isVisible(), "No obstacle brushes.");
		choose(panel, IDC_OBSTACLE_BRUSH_SIZE, 3);
		view.movePointer({ view.client().width / 2, view.client().height / 2 }, true);
		view.pressButton(MouseButton::Left);
		view.releaseButton(MouseButton::Left);
		auto& map = window.current()->map();

		check(map.has_obstacle_area(), "Brush left no area.");
		press(panel, IDC_FILL_OBSTACLE_AREA);
		check(!map.has_obstacle_area() && map.has_previous_obstacle_area(), "The brush lost the selected area.");
		auto count = map.get_recorded_obstacles().size();

		check(count > 0, "Filling the area placed nothing.");
		std::cout << "Placed " << count << " obstacles.\n";
		press(panel, IDC_FILL_OBSTACLE_AREA);
		check(!map.get_recorded_obstacles().empty(), "Refill left the area empty.");
		check(window.command(ID_EDIT_UNDO) && window.current()->map().get_recorded_obstacles().size() == count,
        "Refill could not be undone.");
		check(window.command(ID_EDIT_UNDO) && window.current()->map().has_obstacle_area(), "Undo lost the obstacle area.");
		check(window.command(ID_EDIT_UNDO) && !window.current()->map().has_obstacle_area(), "Undo left an area.");
		window.command(ID_TOOLS_SELECTION_TOOL);
	}

	void exercise_commands()
	{
		editor_test::t_filmed_script player;
		Desktop desktop(player, editor::layout);
		editor::t_editor_window window;

		window.placeContents({ 0, 0, 1100, 700 });
		check(!window.command(ID_FILE_SAVE), "Save needs a document.");
		player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_NEW_CAMPAIGN && dialog.text() != "%title", "New Campaign needs its installed texts.");
			check(dialog.radio(IDC_NEW_MAP_SMALL) == k_map_size_medium, "The default map size changed.");
			press(dialog, IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
			press(dialog, IDC_NEW_MAP_SMALL);
			press(dialog, IDOK);
		});
		check(window.command(ID_FILE_NEW), "New failed.");
		auto* doc = window.current();

		check(doc && doc->multiple() && doc->map().get_size() == k_small_map_size, "New campaign or size was lost.");
		check(!window.command(ID_VIEW_UNDERGROUND), "A new one-level map cannot show the underground.");
		player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_CAMPAIGN_ADD_SECOND_LEVEL) && doc->map().get_num_levels() == 2 && window.view().level() == 0,
        "Could not add the underground.");
		check(window.command(ID_VIEW_UNDERGROUND) && window.view().level() == 1, "Could not go underground.");
		auto road = exercise_brush(window);

		exercise_palettes(window, player, road);
		exercise_obstacles(window);

		t_restrictions restrictions;
		player.then([&](Dialog& dialog) {
			auto& page = *dynamic_cast<Sheet&>(dialog).activePage();

			type(page, IDC_NAME, "The gate");
			type(page, IDC_MAP_DESCRIPTION, "At the castle\nunder the hill.");
			press(page, IDC_MULTIPLAYER);
			auto& conditions = tab(dialog, IDD_MAP_PROPERTIES_WINLOSS);

			press(conditions, IDC_VICTORY_CUSTOMIZE);
			type(conditions, IDC_VICTORY_CONDITION, "Capture the gate.");
			press(conditions, IDC_ENABLE_STANDARD_VICTORY);
			auto& players = tab(dialog, IDD_MAP_PROPERTIES_PLAYER);

			check(!players.control(IDC_MAX_LEVEL).isEnabled(), "A level cap was available with no players.");
			restrictions.customize(dialog);
			assign_priorities(dialog);
			press(dialog, IDOK);
		});
		select_priorities(player);
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES), "The general page failed.");
		restrictions.check_map(doc->map());
		check_priorities(doc->map());
		player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_ALLOWED);

			press(page, IDC_CUSTOM_ALLOWED);
			auto& priorities = tab(dialog, IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE);

			press(priorities, IDC_REMOVE_BUTTON);
			check(priorities.get<List>(IDC_AI_IMPORTANCE_LIST).count() == 2, "Remove did not change the list.");
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES), "Could not cancel map restrictions.");
		restrictions.check_map(doc->map());
		check_priorities(doc->map());
		check(doc->map().get_map_name() == "The gate", "The map name was not applied.");
		check(doc->map().get_map_description() == "At the castle\nunder the hill.", "The description changed.");
		player.then([](Dialog& dialog) {
			auto& page = *dynamic_cast<Sheet&>(dialog).activePage();

			type(page, IDC_NAME, "Test Campaign");
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_CAMPAIGN_PROPERTIES), "The campaign properties failed.");
		player.then([](Dialog& dialog) {
			press(dialog, IDC_NEW_MAP_SMALL);
			press(dialog, IDOK);
		});
		check(window.command(ID_CAMPAIGN_NEW_SCENARIO) && doc->position() == 1, "The new map was not selected.");
		check(window.command(ID_CAMPAIGN_MOVE_SCENARIO_FORWARD) && doc->position() == 0, "Move forward failed.");
		check(window.command(ID_EDIT_UNDO) && doc->position() == 1, "Undo lost the selected map.");
		check(window.command(ID_EDIT_REDO) && doc->position() == 0, "Redo lost the selected map.");
		window.show_scenario(1);
		check(doc->map().get_map_name() == "The gate" && window.hasChanges(), "Scenario selection failed.");
		auto path = platform::file_to_write("Maps/Editor test.h4c");

		doc->save(path);
		check(!window.hasChanges(), "Saved file is still marked as changed.");
		auto exported = platform::file_to_write("Maps/Editor test.txt");

		std::filesystem::remove(exported);
		player.then([&](Dialog& dialog) { typeFile(dialog, exported); });
		check(window.command(ID_FILE_EXPORT_TEXT), "Exporting campaign text failed.");
		std::ifstream lines(exported, std::ios::binary);
		std::string text(std::istreambuf_iterator<char>(lines), {});
		auto title = text.find("The gate");

		check(title != std::string::npos, "Missing scenario name in text.");
		text.replace(title, 8, "Das Tor");
		std::ofstream(exported, std::ios::binary) << text;
		player.then([&](Dialog& dialog) { typeFile(dialog, exported); });
		check(window.command(ID_FILE_IMPORT_TEXT) && doc->map().get_map_name() == "Das Tor", "Translation failed.");
		check(window.command(ID_EDIT_UNDO) && !window.hasChanges(), "Undo across translation lost the saved version.");
		std::ofstream(exported, std::ios::binary) << text.substr(0, text.size() - 10);
		bool rejected = false;

		try
		{
			doc->import_text(exported);
		}
		catch (std::runtime_error const&)
		{
			rejected = true;
		}
		check(rejected && !window.hasChanges() && doc->map().get_map_name() == "The gate", "Bad import changed the campaign.");
		check(window.command(ID_EDIT_UNDO) && window.hasChanges(), "Undo across Save forgot the change.");
		check(window.command(ID_EDIT_REDO) && !window.hasChanges(), "Redo across Save lost the saved revision.");
		check(window.command(ID_FILE_CLOSE) && !window.current(), "Close left a document open.");
		window.open(path);
		doc = window.current();
		check(doc->multiple()->get_name() == "Test Campaign", "Campaign name lost on save.");
		check(doc->campaign().get_map_count() == 2, "Wrong number of scenarios after save.");
		window.show_scenario(1);
		check(doc->map().get_num_levels() == 2 && doc->map().get_map_name() == "The gate", "Map order or levels lost on save.");
		restrictions.check_map(doc->map());
		check_priorities(doc->map());
		check(doc->map().get_const_tile(road).get_road_type() == k_road_dirt, "The road disappeared on save.");
		check(doc->map().get_custom_victory_condition_enabled() && !doc->map().is_standard_victory_condition_enabled()
        && doc->map().get_victory_condition() == "Capture the gate.", "Win conditions disappeared on save.");
		check(window.command(ID_CAMPAIGN_REMOVE_SCENARIO) && doc->campaign().get_map_count() == 1,
        "Remove Scenario failed.");
		check(window.command(ID_CAMPAIGN_REMOVE_SCENARIO) && !doc->has_map() && !window.command(ID_CAMPAIGN_REMOVE_SCENARIO),
        "Could not remove the last scenario.");
		check(!window.command(ID_CAMPAIGN_MAP_PROPERTIES) && !window.command(ID_VIEW_TILE_GRID), "Commands work without a map.");
		check(window.command(ID_EDIT_UNDO) && doc->has_map() && window.command(ID_EDIT_UNDO)
        && doc->campaign().get_map_count() == 2, "Undo failed to restore the maps.");
		check(player.isDone(), "The editor did not show an expected dialog.");
		check(window.onClose(), "Close cancelled on a clean revision.");
		std::cout << "Created, edited, reordered and reopened the two-scenario campaign.\n";
	}

	void exercise_painter()
	{
		auto painter = openWindow(editor::k_window_title, { 1240, 820 }, roomForDialogs(editor::layout));
		Desktop desktop(*painter, editor::layout);
		editor::t_editor_window window;

		desktop.refresh();
		window.placeContents({ 0, 0, 1200, 720 });
		std::string map;
		for (auto const& entry : fs::recursive_directory_iterator(platform::installed_maps()))
			if (entry.path().extension() == ".h4c")
			{
				map = entry.path().string();
				break;
			}
		check(!map.empty(), "No installed .h4c map to draw.");
		std::cout << "Drawing " << map << std::endl;
		window.open(map);
		desktop.refresh();
		desktop.refresh();
		auto& view = window.view();
		auto area = view.client();

		view.movePointer({ area.width / 2, area.height / 2 }, true);
		auto before = view.tile_at_pointer();

		check(before.has_value(), "No tile at the center.");
		view.turnWheel(3);
		check(view.tile_at_pointer() && *view.tile_at_pointer() != *before, "Wheel did not move the map.");
		window.command(ID_VIEW_TILE_GRID);
		check(window.state(ID_VIEW_TILE_GRID).checked, "View options lost the grid.");
		desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-grid.png")), "Could not capture the grid.");
		window.command(ID_VIEW_TILE_GRID);
		desktop.refresh();
		check(painter->savePicture(platform::file_to_write("editor-map.png")), "Could not capture the map.");
		auto& grid = *dynamic_cast<editor::t_work_area&>(*window.contents()).palettes.get_active_window();

		grid.movePointer({ 20, 20 }, true);
		grid.pressButton(MouseButton::Left);
		grid.releaseButton(MouseButton::Left);
		check(view.holding(), "No object attached to the pointer for preview.");
		for (i32 y = 0; y < area.height && !view.drop_allowed(); y += 24)
			for (i32 x = 0; x < area.width && !view.drop_allowed(); x += 24)
				view.movePointer({ x, y }, true);
		if (view.drop_allowed())
		{
			desktop.refresh();
			check(painter->savePicture(platform::file_to_write("editor-preview.png")), "Could not capture the preview.");
		}
		view.cancel_drag();
		window.command(ID_VIEW_PASSABILITY);
		desktop.refresh();
		check(!window.hasChanges(), "Changing the view marked an installed map as changed.");
		check(window.onClose(), "The editor did not close.");
	}
}

static editor_test::t_test const test("window", [] {
	exercise_commands();
	exercise_painter();
	editor_test::check_keys();
	editor_test::draw_main_window();
});
