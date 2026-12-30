// The sheets of a map and of a campaign, and the question about an object whose type has changed.
#include "precompiled.h"

#include "editor_test.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <typeinfo>
#include <utility>
#include <vector>

#include "adv_object_model.h"
#include "adv_object_type.h"
#include "adv_object_type_properties.h"
#include "bad_type_dialog.h"
#include "campaign_editor_strings.h"
#include "campaign_position_choice.h"
#include "default_heroes.h"
#include "dialogs/Layout.h"
#include "editor_adv_object_io.h"
#include "editor_adventure_map.h"
#include "editor_obelisk_data.h"
#include "editor_scenario_cut_scene_info.h"
#include "editor_stationary_adv_object.h"
#include "editor_team_list.h"
#include "material_names.h"
#include "platform/file.h"
#include "inventory.h"
#include "portrait_ids.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;
	using editor_test::reread;
	using editor_test::t_session;
	using editor_test::tab;

	// Opens an installed scenario of a kind.
	void open_where(t_session& session, std::function<bool(t_editor_adventure_map const&)> const& wanted)
	{
		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c")
				continue;

			editor::t_document document(editor::open_campaign(entry.path().string()));

			if (!wanted(document.map()))
				continue;
			std::cout << "Editing " << entry.path().filename().string() << '\n';
			session.window.open(entry.path().string());
			return;
		}
		throw std::runtime_error("No installed scenario is of the kind.");
	}

	// The installed files are single scenarios.
	void new_campaign(t_session& session)
	{
		session.player.then([](Dialog& dialog) {
			press(dialog, IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
			press(dialog, IDOK);
		});
		check(session.window.command(ID_FILE_NEW) && session.window.current()->multiple(), "There is no new campaign.");
	}

	t_editor_adventure_map const& map_of(editor::t_document const& document) { return document.map(); }

	void choose_value(Dialog& dialog, i32 id, i32 value)
	{
		auto& items = dynamic_cast<ItemControl&>(dialog.control(id));

		check(items.itemWith(value) >= 0, "Control " + std::to_string(id) + " has no item " + std::to_string(value));
		choose(dialog, id, items.itemWith(value));
	}

	i32 value_of(Dialog& dialog, i32 id)
	{
		auto& items = dynamic_cast<ItemControl&>(dialog.control(id));

		return static_cast<i32>(items.itemData(items.selected()));
	}

	// The next message says this, and goes.
	void expect(t_session& session, std::string const& text)
	{
		session.player.then([text](Dialog& box) {
			bool said = false;

			for (auto* child : box.children())
				said = said || child->text() == captionShowing(text);
			check(said, "Another message than: " + text);
			check(box.text() == editor::k_window_title, "The message has the title " + box.text());
			press(box, IDOK);
		});
	}

	void run(t_session& session, i32 command)
	{
		check(session.window.command(command), "The command is disabled.");
		check(session.player.isDone(), "The dialog did not take all the steps.");
	}

	Page* page_in_front(Dialog& sheet) { return dynamic_cast<Sheet&>(sheet).activePage(); }

	void order_pages()
	{
		t_session session;
		std::vector<i32> const pages = { IDD_MAP_PROPERTIES_GENERAL,  IDD_MAP_PROPERTIES_WINLOSS,   IDD_MAP_PROPERTIES_PLAYER,
			                             IDD_MAP_PROPERTIES_TEAMS,    IDD_MAP_PROPERTIES_OBELISKS,  IDD_MAP_PROPERTIES_ALLOWED,
			                             IDD_MAP_PROPERTIES_ALLOWED,  IDD_MAP_PROPERTIES_ALLOWED,   IDD_MAP_PROPERTIES_ALLOWED,
			                             IDD_MAP_PROPERTIES_CUT_SCENE, IDD_MAP_PROPERTIES_CUT_SCENE,
			                             IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE };

		for (bool campaign : { false, true })
		{
			if (campaign)
				new_campaign(session);
			else
				open_where(session, [](auto const&) { return true; });

			auto const old = session.window.current()->modified();

			size_t count = 1;

			for (size_t i = 0; i < count; ++i)
			{
				std::string title;

				session.player.then([&](Dialog& dialog) {
					auto& sheet = dynamic_cast<Sheet&>(dialog);
					std::vector<i32> found;

					for (Page* page : sheet.pages())
						if (page->id() != IDD_MAP_PROPERTIES_EVENTS)
							found.push_back(page->id());
					check(std::equal(pages.begin(), pages.end(), found.begin()) && found.size() == pages.size() + campaign
					      && (!campaign || found.back() == IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS), "The pages have another order.");
					count = sheet.pages().size();
					title = sheet.pages()[i]->text();
					check(!title.empty() && title[0] != '%', "A page has no title.");
					sheet.setActivePage(*sheet.pages()[i]);
					Desktop::current().refresh();
					press(dialog, IDOK);
				});
				run(session, ID_CAMPAIGN_MAP_PROPERTIES);
				// As in the original, the artifacts that the game has no longer lose their marks for the carryover of a new map.
				check(session.window.current()->modified() == old || (campaign && i == count - 1),
				      "The page " + title + " changed the map by itself.");
			}
		}
	}

	void name_map()
	{
		t_session session;

		open_where(session, [](auto const&) { return true; });

		auto& document = *session.window.current();
		std::string const old = document.map().get_map_name();

		session.player.then([](Dialog& dialog) {
			auto& general = tab(dialog, IDD_MAP_PROPERTIES_GENERAL);

			type(general, IDC_NAME, "");
			check(!dialog.control(IDOK).isEnabled(), "A map without a name can be accepted.");
			type(general, IDC_NAME, " ");
			check(dialog.control(IDOK).isEnabled(), "A map with a name cannot be accepted.");
			type(general, IDC_NAME, "Two\\Rivers");
			type(general, IDC_MAP_DESCRIPTION, "One line\r\nand another");
			type(general, IDC_CARRYOVER_DESCRIPTION, "Bring Emilia.");
			press(general, IDC_MAP_DIFFICULTY + 4);
			press(general, IDC_MULTIPLAYER);
			press(dialog, IDOK);
		});

		bool const multiplayer = map_of(document).get_is_multiplayer();

		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const again = reread(document);

		check(map_of(*again).get_map_name() == "Two\\Rivers" && map_of(*again).get_map_description() == "One line\nand another"
		      && map_of(*again).get_carryover_description() == "Bring Emilia." && map_of(*again).get_map_difficulty() == 4
		      && map_of(*again).get_is_multiplayer() != multiplayer, "The file has other texts of the map.");
		run(session, ID_EDIT_UNDO);
		check(document.map().get_map_name() == old && !document.modified(), "The map's name could not be undone.");
	}

	void win_and_lose()
	{
		t_session session;

		open_where(session, [](auto const& map) { return map.is_standard_victory_condition_enabled() && !map.get_custom_loss_condition_enabled(); });

		auto& document = *session.window.current();

		document.map().clear_custom_victory_condition();
		session.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_WINLOSS);

			check(!page.control(IDC_LOSS_CONDITION).isEnabled() && !page.control(IDC_LOSS_CONDITION).text().empty(), "The usual defeat is not shown.");
			press(page, IDC_ENABLE_STANDARD_VICTORY);
			press(page, IDC_LOSS_CUSTOMIZE);
			press(page, IDC_VICTORY_CUSTOMIZE);
			type(page, IDC_LOSS_CONDITION, " \r\n ");
			type(page, IDC_VICTORY_CONDITION, "");
			turnToPage(dialog, IDD_MAP_PROPERTIES_GENERAL);
			press(dialog, IDOK);
			check(page_in_front(dialog) == &page && page.control(IDC_LOSS_CONDITION).hasFocus(), "The missing defeat is not in front.");
			type(page, IDC_LOSS_CONDITION, "Lose Emilia.");
			press(dialog, IDOK);
			check(page.control(IDC_VICTORY_CONDITION).hasFocus(), "The missing victory is not in front.");
			type(page, IDC_VICTORY_CONDITION, "Find the gate.\r\nOpen it.");
			press(dialog, IDOK);
		});
		expect(session, k_error_map_no_loss_condition_str);
		expect(session, k_error_map_no_victory_condition_str);
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const again = reread(document);

		check(!map_of(*again).is_standard_victory_condition_enabled() && map_of(*again).get_loss_condition() == "Lose Emilia."
		      && map_of(*again).get_victory_condition() == "Find the gate.\nOpen it.", "The file has another end of the map.");
		run(session, ID_EDIT_UNDO);
		check(map_of(document).is_standard_victory_condition_enabled() && !map_of(document).get_custom_loss_condition_enabled(), "The end of the map could not be undone.");
	}

	void rank_artifact()
	{
		t_session session;

		open_where(session, [](auto const&) { return true; });

		auto& document = *session.window.current();
		t_artifact_ai_importance_map ranks;

		ranks[k_artifact_adamantine_shield] = k_ai_importance_vital;
		document.map().set_artifact_ai_importance_map(ranks);
		session.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE);

			choose(page, IDC_AI_IMPORTANCE_LIST, 0);
			press(page, IDC_EDIT_BUTTON);
			press(dialog, IDOK);
		});
		session.player.thenDesktop([](Desktop& desktop) { desktop.chooseFromContextMenu(ID_AI_IMPORTANCE_HIGH); });
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
		ranks[k_artifact_adamantine_shield] = k_ai_importance_high;
		check(map_of(*reread(document)).get_artifact_ai_importance_map() == ranks, "The file has another importance.");
	}

	void reward_obelisks()
	{
		t_session session;

		open_where(session, [](auto const&) { return true; });

		auto& document = *session.window.current();

		session.player.then([&](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_OBELISKS);
			auto& rewards = page.get<List>(IDC_REWARD_LIST);
			auto buttons = [&page](bool add, bool change) {
				check(page.control(IDC_ADD_ARTIFACT_REWARD).isEnabled() == add && page.control(IDC_ADD_MATERIAL_REWARD).isEnabled() == add
				      && page.control(IDC_REWARD_LIST).isEnabled() == add && page.control(IDC_EDIT_REWARD).isEnabled() == change
				      && page.control(IDC_DELETE_REWARD).isEnabled() == change, "Wrong buttons for the rewards.");
			};

			check(page.get<Combo>(IDC_OBELISK_COLOR).count() == k_obelisk_color_count, "Wrong number of colors.");
			choose_value(page, IDC_OBELISK_COLOR, k_obelisk_green);
			buttons(false, false);
			press(page, IDC_CUSTOM_REWARDS);
			while (rewards.count() > 0)
				press(page, IDC_DELETE_REWARD);
			buttons(true, false);
			// Nothing to give.
			press(dialog, IDOK);
			check(page_in_front(dialog) == &page && rewards.hasFocus(), "The list without rewards is not in front.");

			press(page, IDC_ADD_MATERIAL_REWARD); // cancelled
			check(rewards.count() == 0, "Cancel gave a reward.");
			press(page, IDC_ADD_MATERIAL_REWARD);
			press(page, IDC_ADD_ARTIFACT_REWARD);
			press(page, IDC_ADD_MATERIAL_REWARD);
			check(rewards.count() == 3 && rewards.selected() == 2, "The new rewards are not in the list.");
			buttons(true, true);
			rewards.focus();
			dialog.pressKey({ Key::Delete });
			check(rewards.count() == 2 && rewards.selected() == 1, "The Delete key left the reward.");
			press(page, IDC_EDIT_REWARD); // the artifacts
			choose(page, IDC_REWARD_LIST, 0);
			rewards.doubleClick(); // the material
			check(rewards.itemText(0).find("77") != std::string::npos && rewards.selected() == 0, "The reward shows another amount.");

			check(!page.control(IDC_NEEDED_COUNT).isEnabled(), "A number is there without its box.");
			press(page, IDC_HAS_NEEDED_COUNT);
			type(page, IDC_NEEDED_COUNT, "0");
			choose_value(page, IDC_OBELISK_COLOR, k_obelisk_gold);
			press(dialog, IDOK);
			check(value_of(page, IDC_OBELISK_COLOR) == k_obelisk_green && page.control(IDC_NEEDED_COUNT).hasFocus(), "The wrong number is not in front.");
			type(page, IDC_NEEDED_COUNT, "65535");
			press(dialog, IDOK);
			type(page, IDC_NEEDED_COUNT, "3");
			// The page keeps the other color meanwhile.
			choose_value(page, IDC_OBELISK_COLOR, k_obelisk_gold);
			choose_value(page, IDC_OBELISK_COLOR, k_obelisk_green);
			check(rewards.count() == 2 && page.control(IDC_NEEDED_COUNT).text() == "3" && page.get<Button>(IDC_HAS_NEEDED_COUNT).check(),
			      "The page forgot a color.");
			press(dialog, IDOK);
		});
		expect(session, k_error_obelisk_no_reward_str);
		session.player.then([](Dialog& material) { press(material, IDCANCEL); });
		session.player.then([](Dialog& material) {
			check(material.text() == k_material_reward_create_title_str.get() && material.control(IDC_REWARD_AMOUNT).text() == "3000"
			      && value_of(material, IDC_REWARD_MATERIAL) == k_gold, "A new material does not begin with 3000 gold.");
			type(material, IDC_REWARD_AMOUNT, "0");
			check(!material.control(IDOK).isEnabled(), "Nothing can be a reward.");
			type(material, IDC_REWARD_AMOUNT, "12");
			choose_value(material, IDC_REWARD_MATERIAL, k_mercury);
			press(material, IDOK);
		});
		session.player.then([](Dialog& artifacts) {
			choose_value(artifacts, IDC_ARTIFACT_LIST, k_artifact_adamantine_shield);
			type(artifacts, IDC_CREATE_ARTIFACT_AMOUNT, "2");
			press(artifacts, IDOK);
		});
		session.player.then([](Dialog& material) { press(material, IDOK); });
		session.player.then([](Dialog& artifacts) {
			check(value_of(artifacts, IDC_ARTIFACT_LIST) == k_artifact_adamantine_shield && artifacts.control(IDC_CREATE_ARTIFACT_AMOUNT).text() == "2",
			      "The dialog does not show the artifacts that there are.");
			type(artifacts, IDC_CREATE_ARTIFACT_AMOUNT, "5");
			press(artifacts, IDOK);
		});
		session.player.then([](Dialog& material) {
			check(material.text() == k_material_reward_edit_title_str.get() && material.control(IDC_REWARD_AMOUNT).text() == "12"
			      && value_of(material, IDC_REWARD_MATERIAL) == k_mercury, "The dialog does not show the material that there is.");
			type(material, IDC_REWARD_AMOUNT, "77");
			press(material, IDOK);
		});
		expect(session, k_error_obelisk_needed_too_low_str);
		expect(session, k_error_obelisk_needed_too_high_str);

		t_editor_obelisk_data const old = map_of(document).get_obelisk_data(k_obelisk_green);

		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const again = reread(document);
		auto const& data = map_of(*again).get_obelisk_data(k_obelisk_green);

		check(data.has_custom_rewards() && data.get_needed_count() == 3 && data.get_reward_list().size() == 2, "The file has other rewards.");
		check(data.get_reward_list().front().get_type() == k_obelisk_reward_material && data.get_reward_list().front().get_material() == k_mercury
		      && data.get_reward_list().front().get_amount() == 77 && data.get_reward_list().back().get_amount() == 5
		      && std::as_const(*data.get_reward_list().back().get_artifact()).get_type() == k_artifact_adamantine_shield, "The file has other rewards.");
		check(!map_of(*again).get_obelisk_data(k_obelisk_gold).has_needed_count(), "Another color needs a number.");

		// Back to what the game gives.
		session.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_OBELISKS);

			choose_value(page, IDC_OBELISK_COLOR, k_obelisk_green);
			press(page, IDC_CUSTOM_REWARDS);
			press(page, IDC_HAS_NEEDED_COUNT);
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
		check(!map_of(document).get_obelisk_data(k_obelisk_green).has_custom_rewards()
		      && !map_of(document).get_obelisk_data(k_obelisk_green).has_needed_count(), "The rewards are still the author's.");
		run(session, ID_EDIT_UNDO);
		run(session, ID_EDIT_UNDO);
		check(map_of(document).get_obelisk_data(k_obelisk_green).get_reward_list() == old.get_reward_list() && !document.modified(),
		      "The rewards could not be undone.");

		// The pages with a mistake come to the front, although nobody has opened them.
		document.map().get_obelisk_data(k_obelisk_gold).set_reward_list({});
		session.player.then([](Dialog& dialog) {
			press(dialog, IDOK);
			check(page_in_front(dialog)->id() == IDD_MAP_PROPERTIES_OBELISKS, "The page of the oracles is not in front.");
			press(dialog, IDCANCEL);
		});
		expect(session, k_error_obelisk_no_reward_str);
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
	}

	i32 player_count(t_editor_adventure_map const& map) { return map.get_player_count(); }

	void set_players()
	{
		t_session session;

		open_where(session, [](auto const& map) { return player_count(map) == 4; });

		auto& document = *session.window.current();
		std::vector<t_player_color> present;

		for (i32 i = 0; i < k_max_players; ++i)
			if (map_of(document).is_player_present(t_player_color(i)))
				present.push_back(t_player_color(i));

		session.player.then([&](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_PLAYER);

			for (i32 type = 0; type < k_town_type_count; ++type)
				check(page.control(IDC_ALIGNMENT_LIFE + type).text() == get_alignment_name(t_town_type(type)), "An alignment has another name.");
			check(page.get<Combo>(IDC_CHOICE_PLAYER).count() == i32(present.size()), "Wrong number of players.");
			for (auto color : present)
			{
				t_editor_player_info::t_alignment_set legal;

				choose_value(page, IDC_CHOICE_PLAYER, color);
				map_of(document).get_player_info(color).get_legal_alignments(legal);
				check(page.control(IDC_CUSTOM_ALIGNMENTS).isEnabled() == (legal.count() > 1)
				      && (legal.count() > 1 || !page.get<Button>(IDC_CUSTOM_ALIGNMENTS).check()), "A player without a choice has one.");
				if (page.get<Button>(IDC_HUMAN_CHECKBOX).check())
					press(page, IDC_HUMAN_CHECKBOX);
			}
			press(dialog, IDOK);
			check(page.control(IDC_HUMAN_CHECKBOX).hasFocus(), "The box for a human is not in front.");
			choose_value(page, IDC_CHOICE_PLAYER, present[1]);
			press(page, IDC_HUMAN_CHECKBOX);
			if (!page.get<Button>(IDC_HAS_MAX_LEVEL).check())
				press(page, IDC_HAS_MAX_LEVEL);
			type(page, IDC_MAX_LEVEL, "0");
			choose_value(page, IDC_CHOICE_PLAYER, present[0]);
			press(dialog, IDOK);
			check(value_of(page, IDC_CHOICE_PLAYER) == present[1] && page.control(IDC_MAX_LEVEL).hasFocus(), "The wrong level is not in front.");
			type(page, IDC_MAX_LEVEL, "65540");
			choose_value(page, IDC_AI_IMPORTANCE, k_ai_importance_vital);
			press(dialog, IDOK);
		});
		expect(session, k_error_player_no_humans_str);
		expect(session, k_error_player_max_level_too_low_str);
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const again = reread(document);
		auto const& info = map_of(*again).get_player_info(present[1]);

		check(info.can_be_human() && !map_of(*again).get_player_info(present[0]).can_be_human() && info.has_max_level() && info.get_max_level() == 4
		      && info.get_ai_importance() == k_ai_importance_vital, "The file has other players.");
		run(session, ID_EDIT_UNDO);
		check(!document.modified(), "The players could not be undone.");

		// Of the alignments one has to be left.
		auto const free = std::find_if(present.begin(), present.end(), [&](t_player_color color) {
			t_editor_player_info::t_alignment_set legal;

			map_of(document).get_player_info(color).get_legal_alignments(legal);
			return legal.count() > 1;
		});

		check(free != present.end(), "No player of this map has a choice.");
		session.player.then([&](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_PLAYER);
			i32 left = 0;

			choose_value(page, IDC_CHOICE_PLAYER, *free);
			if (!page.get<Button>(IDC_CUSTOM_ALIGNMENTS).check())
				press(page, IDC_CUSTOM_ALIGNMENTS);
			for (i32 id = IDC_ALIGNMENT_LIFE; id < IDC_ALIGNMENT_LIFE + i32(k_town_type_count); ++id)
				if (page.control(id).isEnabled() && page.get<Button>(id).check())
					press(page, id);
			for (i32 id = IDC_ALIGNMENT_LIFE; id < IDC_ALIGNMENT_LIFE + i32(k_town_type_count); ++id)
				if (page.get<Button>(id).check())
				{
					check(!page.control(id).isEnabled(), "The last alignment can go.");
					++left;
				}
			check(left == 1, "The player has no alignment left.");
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const chosen = reread(document);
		t_editor_player_info::t_alignment_set alignments;

		map_of(*chosen).get_player_info(*free).get_alignments(alignments);
		check(map_of(*chosen).get_player_info(*free).get_alignments_customized() && alignments.count() == 1, "The file has other alignments.");
		run(session, ID_EDIT_UNDO);

		// Nobody opens the page, and it comes to the front nevertheless.
		for (auto color : present)
			document.map().get_player_info(color).set_can_be_human(false);
		session.player.then([](Dialog& dialog) {
			press(dialog, IDOK);
			check(page_in_front(dialog)->id() == IDD_MAP_PROPERTIES_PLAYER, "The page of the players is not in front.");
			press(dialog, IDCANCEL);
		});
		expect(session, k_error_player_no_humans_str);
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
		for (auto color : present)
			document.map().get_player_info(color).set_can_be_human(true);

		static i32 const labels[] = { IDC_PLAYER_1_LABEL, IDC_PLAYER_2_LABEL, IDC_PLAYER_3_LABEL, IDC_PLAYER_4_LABEL, IDC_PLAYER_5_LABEL, IDC_PLAYER_6_LABEL };
		static i32 const rows[] = { IDC_PLAYER_1_TEAM_1, IDC_PLAYER_2_TEAM_1, IDC_PLAYER_3_TEAM_1, IDC_PLAYER_4_TEAM_1, IDC_PLAYER_5_TEAM_1, IDC_PLAYER_6_TEAM_1 };
		auto button = [](Dialog& page, t_player_color color, i32 team) { return page.get<Button>(rows[color]).group().at(team)->id(); };

		session.player.then([&](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_TEAMS);

			if (!page.get<Button>(IDC_ENABLE_TEAMS).check())
				press(page, IDC_ENABLE_TEAMS);
			press(page, IDC_TEAM_COUNT_3);
			check(!page.control(IDC_TEAM_COUNT_4).isEnabled(), "Four players can have four teams.");
			for (size_t i = 0; i < present.size(); ++i)
				press(page, button(page, present[i], i == 0 ? 0 : 2));
			// Of three teams the second is empty, and goes.
			auto& label = page.get<Text>(labels[present[1]]);

			label.click();
			check(page.control(button(page, present[1], 2)).hasFocus() && label.isFocusShown(), "A click on a player does not go to the team.");
			page.get<Text>(labels[present[0]]).click();
			check(page.control(button(page, present[0], 0)).hasFocus() && !label.isFocusShown(), "The mark stays on a player.");
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		t_editor_team_list const teams = map_of(*reread(document)).get_teams();

		check(teams.size() == 2 && teams[0].count() == 1 && teams[0].test(present[0]) && teams[1].count() == present.size() - 1, "The file has other teams.");
		session.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_TEAMS);

			check(page.radio(IDC_TEAM_COUNT_1) == 1, "The page shows other teams.");
			press(page, IDC_ENABLE_TEAMS);
			check(page.radio(IDC_TEAM_COUNT_1) == -1, "Teams that are off have a number.");
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
		check(!map_of(document).has_player_teams(), "The teams are still there.");
		run(session, ID_EDIT_UNDO);
		check(map_of(document).get_teams().size() == 2, "The teams could not be undone.");
	}

	void allow_heroes()
	{
		t_session session;

		open_where(session, [](auto const&) { return true; });
		session.player.then([](Dialog& dialog) {
			auto& page = tab(dialog, IDD_MAP_PROPERTIES_ALLOWED);
			auto& list = page.get<CheckList>(IDC_ALLOWED_LIST);
			t_default_hero_list heroes;
			i32 row = 0;

			for (i32 hero_class = 0; hero_class < k_hero_class_basic_count; ++hero_class)
				for (bool male : { false, true })
					for (auto const& hero : heroes.get_unused(t_hero_class(hero_class), male))
						check(list.itemText(row++) == hero.name, "The heroes are not in the order of their classes.");
			check(row == list.count() && row > 0, "The page has other heroes.");
			press(dialog, IDCANCEL);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
	}

	void tell_story()
	{
		t_session session;

		open_where(session, [](auto const& map) { return !map.get_prologue() && !map.get_epilogue(); });

		auto& document = *session.window.current();
		auto page_of = [](Dialog& dialog, std::string const& title) -> Page& {
			auto& sheet = dynamic_cast<Sheet&>(dialog);

			for (Page* page : sheet.pages())
				if (page->text() == title)
				{
					sheet.setActivePage(*page);
					Desktop::current().refresh();
					return *page;
				}
			throw std::runtime_error("There is no page " + title);
		};

		session.player.then([&](Dialog& dialog) {
			auto& page = page_of(dialog, k_adventure_map_prologue_page_title_str);
			auto& images = page.get<List>(IDC_CUT_SCENE_IMAGE_LIST);
			auto& picture = page.get<Picture>(IDC_CUT_SCENE_IMAGE);
			std::set<std::vector<u32>> pictures;

			check(!images.isEnabled() && !page.control(IDC_CUT_SCENE_VOICE_OVER).isEnabled() && !page.control(IDC_CUT_SCENE_MESSAGE).isEnabled()
			      && picture.image().pixels.empty(), "A map without a prologue has the fields of one.");
			press(page, IDC_ENABLE_CUT_SCENE);
			check(images.selected() == 0 && page.get<Combo>(IDC_CUT_SCENE_VOICE_OVER).selected() == 0, "The first picture is not selected.");
			for (i32 i = 0; i < images.count(); ++i)
			{
				choose(page, IDC_CUT_SCENE_IMAGE_LIST, i);
				// Some have a line less.
				check(picture.image().width == 192 && (picture.image().height == 154 || picture.image().height == 153),
				      "The picture " + images.itemText(i) + " is missing.");
				pictures.insert(picture.image().pixels);
			}
			std::cout << images.count() << " scenes, " << pictures.size() << " different pictures, "
			          << page.get<Combo>(IDC_CUT_SCENE_VOICE_OVER).count() << " voices\n";
			check(pictures.size() > 60, "The pictures are all the same.");
			choose_value(page, IDC_CUT_SCENE_IMAGE_LIST, k_scenario_cut_scene_image_might_intro);
			choose_value(page, IDC_CUT_SCENE_VOICE_OVER, k_scenario_cut_scene_voice_over_might_a_prologue);
			type(page, IDC_CUT_SCENE_MESSAGE, "Once upon a time");

			auto& epilogue = page_of(dialog, k_adventure_map_epilogue_page_title_str);

			press(epilogue, IDC_ENABLE_CUT_SCENE);
			press(epilogue, IDC_ENABLE_CUT_SCENE);
			check(epilogue.get<List>(IDC_CUT_SCENE_IMAGE_LIST).selected() == -1, "The epilogue is still there.");
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);

		auto const again = reread(document);
		auto const* prologue = map_of(*again).get_prologue();

		check(prologue && *prologue == t_editor_scenario_cut_scene_info("Once upon a time", k_scenario_cut_scene_image_might_intro,
		                                                               k_scenario_cut_scene_voice_over_might_a_prologue)
		      && !map_of(*again).get_epilogue(), "The file has another story.");
		session.player.then([&](Dialog& dialog) {
			auto& page = page_of(dialog, k_adventure_map_prologue_page_title_str);

			check(value_of(page, IDC_CUT_SCENE_IMAGE_LIST) == k_scenario_cut_scene_image_might_intro
			      && value_of(page, IDC_CUT_SCENE_VOICE_OVER) == k_scenario_cut_scene_voice_over_might_a_prologue
			      && page.control(IDC_CUT_SCENE_MESSAGE).text() == "Once upon a time" && page.get<Picture>(IDC_CUT_SCENE_IMAGE).image().width == 192,
			      "The page shows another prologue.");
			press(page, IDC_ENABLE_CUT_SCENE);
			press(dialog, IDOK);
		});
		run(session, ID_CAMPAIGN_MAP_PROPERTIES);
		check(!map_of(document).get_prologue(), "The prologue is still there.");
		run(session, ID_EDIT_UNDO);
		check(map_of(document).get_prologue() && map_of(document).get_prologue()->get_text() == "Once upon a time", "The prologue could not be undone.");
	}

	void describe_campaign()
	{
		t_session session;

		new_campaign(session);

		auto& document = *session.window.current();
		auto& campaign = *document.multiple();
		std::string const old = campaign.get_name();

		campaign.clear_carryin();
		campaign.clear_carryout();
		campaign.set_choice(t_campaign_position_choice());

		std::string balloon;
		std::vector<i32> const& portraits = get_portrait_ids(k_hero_class_thief, false);

		session.player.then([&](Dialog& dialog) {
			auto& names = tab(dialog, IDD_CAMPAIGN_PROPERTIES_NAME);

			type(names, IDC_NAME, "  ");
			press(dialog, IDOK);
			check(names.control(IDC_NAME).hasFocus(), "The name is not in front.");
			type(names, IDC_NAME, "The Long Road");
			type(names, IDC_CAMPAIGN_DESCRIPTION, "First\r\nSecond");

			auto& carryover = tab(dialog, IDD_CAMPAIGN_PROPERTIES_CARRYOVER);
			auto& list = carryover.get<List>(IDC_CARRYIN_CAMPAIGNS);

			press(carryover, IDC_CARRYOUT);
			check(!list.isEnabled() && !carryover.control(IDC_NEW_CARRYIN).isEnabled(), "Names of campaigns without their box.");
			press(carryover, IDC_CARRYIN);
			press(dialog, IDOK);
			check(page_in_front(dialog) == &carryover && carryover.control(IDC_NEW_CARRYIN).hasFocus(), "The missing names are not in front.");
			check(!carryover.control(IDC_EDIT_CARRYIN).isEnabled() && !carryover.control(IDC_REMOVE_CARRYIN).isEnabled(), "Nothing can be edited.");
			for (i32 i = 0; i < 3; ++i)
				press(carryover, IDC_NEW_CARRYIN);
			check(list.count() == 3 && list.selected() == 2, "The new names are not in the list.");
			choose(carryover, IDC_CARRYIN_CAMPAIGNS, 0);
			list.focus();
			dialog.pressKey({ Key::Delete });
			check(list.count() == 2 && list.selected() == 0, "The Delete key left the name.");
			choose(carryover, IDC_CARRYIN_CAMPAIGNS, 1);
			list.doubleClick();

			auto& positions = tab(dialog, IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION);
			auto& picture = positions.get<Picture>(IDC_PORTRAIT);

			check(!positions.control(IDC_CHOICE_TEXT).isEnabled() && picture.image().pixels.empty(), "Positions without their box.");
			press(positions, IDC_ENABLE_POSITION_CHOICE);
			check(positions.control(IDC_CHOICE_TEXT).isEnabled() && !positions.control(IDC_HERO_CLASS).isEnabled(), "Wrong fields of a position.");
			press(dialog, IDOK); // no text
			check(positions.control(IDC_CHOICE_TEXT).hasFocus(), "The missing text is not in front.");
			type(positions, IDC_CHOICE_TEXT, "Who are you?");
			type(positions, IDC_MAX_HUMAN_POSITIONS, "7");
			press(dialog, IDOK); // too many
			type(positions, IDC_MAX_HUMAN_POSITIONS, "2");
			press(dialog, IDOK); // no positions
			press(positions, IDC_HUMAN_CHECKBOX);
			check(picture.image().pixels != editor::portrait_picture(-1).pixels && positions.control(IDC_BALLOON_HELP).text() == positions.control(IDC_RIGHT_CLICK_TEXT).text()
			      && !positions.control(IDC_BALLOON_HELP).text().empty() && !positions.control(IDC_BALLOON_HELP).isEnabled(),
			      "The portrait does not have the name of its hero.");
			press(dialog, IDOK); // one position
			choose_value(positions, IDC_HERO_CLASS, k_hero_class_thief);
			choose_value(positions, IDC_GENDER, false);

			auto const first = picture.image().pixels;

			step(positions, IDC_PORTRAIT_SPIN, 1);
			check(picture.image().pixels != first, "The arrow does not change the portrait.");
			balloon = positions.control(IDC_BALLOON_HELP).text();
			choose_value(positions, IDC_CHOICE_PLAYER, k_player_teal);
			check(!positions.get<Button>(IDC_HUMAN_CHECKBOX).check() && picture.image().pixels.empty(), "Another player has the same position.");
			press(positions, IDC_HUMAN_CHECKBOX);
			step(positions, IDC_PORTRAIT_SPIN, -1);
			press(positions, IDC_CUSTOMIZE_HELP_STRINGS);
			type(positions, IDC_BALLOON_HELP, "The wise one");
			type(positions, IDC_RIGHT_CLICK_TEXT, "Knows much.");
			type(positions, IDC_MAX_HUMAN_POSITIONS, "3");
			press(dialog, IDOK); // more humans than positions
			step(positions, IDC_MAX_HUMAN_POSITIONS_SPIN, -1);
			choose_value(positions, IDC_CHOICE_PLAYER, k_player_red);
			check(value_of(positions, IDC_HERO_CLASS) == k_hero_class_thief && value_of(positions, IDC_GENDER) == false
			      && positions.get<Spin>(IDC_PORTRAIT_SPIN).position() == 1 && positions.control(IDC_BALLOON_HELP).text() == balloon,
			      "The page forgot a position.");
			press(dialog, IDOK);
		});
		expect(session, k_error_campaign_no_name_str);
		expect(session, k_error_campaign_no_carryin_names_str);
		for (char const* name : { "One", "Two", "Three" })
			session.player.then([name](Dialog& question) {
				check(question.text() == k_new_carryin_title.get(), "Another question.");
				type(question, IDC_ENTER_STRING_TEXT, name);
				press(question, IDOK);
			});
		session.player.then([](Dialog& question) {
			check(question.text() == k_edit_carryin_title.get() && question.control(IDC_ENTER_STRING_TEXT).text() == "Three", "Another name is edited.");
			type(question, IDC_ENTER_STRING_TEXT, "Four");
			press(question, IDOK);
		});
		expect(session, k_error_campaign_no_choice_text_str);
		session.player.then([](Dialog& box) {
			check(box.children().at(1)->text().find("%") == std::string::npos, "The message has a placeholder.");
			press(box, IDOK);
		});
		expect(session, k_error_campaign_not_enough_choices_str);
		expect(session, k_error_campaign_not_enough_choices_str);
		expect(session, k_error_campaign_max_less_than_choices_str);
		run(session, ID_CAMPAIGN_CAMPAIGN_PROPERTIES);

		auto const again = reread(document);
		auto const& read = *again->multiple();
		auto const& choice = read.get_choice();

		check(read.get_name() == "The Long Road" && read.get_description() == "First\nSecond", "The file has another name of the campaign.");
		check(read.has_carryout() && read.has_carryin() && read.get_carryin_campaigns().size() == 2 && read.get_carryin_campaigns()[0] == "Two"
		      && read.get_carryin_campaigns()[1] == "Four", "The file has other campaigns.");
		check(choice.is_enabled() && choice.get_text() == "Who are you?" && choice.get_max_human_positions() == 2 && choice.is_enabled(k_player_red)
		      && choice.get_portrait(k_player_red) == portraits.at(1) && !choice.has_custom_help(k_player_red) && !choice.is_enabled(k_player_blue),
		      "The file has another choice of positions.");
		check(choice.is_enabled(k_player_teal) && choice.has_custom_help(k_player_teal) && choice.get_help_balloon_text(k_player_teal) == "The wise one"
		      && choice.get_right_click_text(k_player_teal) == "Knows much.", "The file has other texts of a position.");
		run(session, ID_EDIT_UNDO);
		check(document.multiple()->get_name() == old && !document.multiple()->has_carryin() && !document.multiple()->get_choice().is_enabled(),
		      "The campaign could not be undone.");

		// A file can have a position without a portrait.
		t_campaign_position_choice damaged;

		damaged.set_enabled(true);
		damaged.set_text("Who?");
		damaged.set_max_human_positions(1);
		damaged.set_enabled(k_player_red, true);
		damaged.set_enabled(k_player_blue, true);
		damaged.set_portrait(k_player_blue, -1);
		document.multiple()->set_choice(damaged);
		session.player.then([](Dialog& dialog) {
			auto& positions = tab(dialog, IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION);

			press(dialog, IDOK);
			check(value_of(positions, IDC_CHOICE_PLAYER) == k_player_blue, "The position without a portrait is not named.");
			press(dialog, IDCANCEL);
		});
		expect(session, k_error_campaign_no_choice_portrait_str);
		run(session, ID_CAMPAIGN_CAMPAIGN_PROPERTIES);
	}

	// The map as it stands in a file, with another type for one of its objects.
	std::string damage(t_editor_adventure_map const& map, i32 id, t_qualified_adv_object_type const& type)
	{
		std::stringbuf whole;
		std::stringbuf object;
		std::stringbuf own;
		std::stringbuf other;
		auto const& changed = dynamic_cast<t_editor_stationary_adv_object const&>(map.get_editor_object(id));

		check(map.write(whole) && write_editor_adv_object(object, changed), "The map could not be written.");
		write(own, changed.get_model().get_qualified_type());
		write(other, type);

		std::string bytes = whole.str();
		size_t const place = bytes.find(object.str());
		size_t const inside = object.str().find(own.str(), object.str().find(changed.get_model_name()) + changed.get_model_name().size());

		check(place != std::string::npos && inside != std::string::npos, "The object is not in the file.");
		bytes.replace(place + inside, own.str().size(), other.str());
		return bytes;
	}

	void change_type()
	{
		t_session session;
		// Two sorts of objects without properties of their own.
		auto plain = [](t_editor_adv_object const& object) { return typeid(object) == typeid(t_editor_stationary_adv_object); };
		auto type_of = [](t_editor_adv_object const& object) { return dynamic_cast<t_editor_stationary_adv_object const&>(object).get_model().get_qualified_type(); };
		i32 id = editor_test::place_new(session, plain);
		auto const old_type = type_of(map_of(*session.window.current()).get_editor_object(id));

		id = editor_test::place_new(session, [&](auto const& object) { return plain(object) && type_of(object).get() != old_type.get(); });

		auto const& map = map_of(*session.window.current());
		auto const new_type = type_of(map.get_editor_object(id));
		auto const name = map.get_editor_object(id).get_name();
		auto const bytes = damage(map, id, old_type);
		auto answer = [&](i32 button, std::string const& kind) {
			session.player.then([button, kind](Dialog& dialog) {
				auto const& message = dialog.control(IDC_BAD_TYPE_MESSAGE).text();

				check(dialog.id() == IDD_BAD_TYPE && dialog.text().find('%') == std::string::npos, "Another question.");
				check(message.find('%') == std::string::npos && message.find(kind) != std::string::npos, "The question does not name the type: " + message);
				if (button)
					press(dialog, button);
				else
					dialog.pressKey({ Key::Escape });
			});
		};
		std::string const kind = get_adv_object_type_properties(old_type.get()).get_keyword();

		for (i32 button : { i32(IDYES), i32(IDC_YES_ALL), i32(IDCANCEL), 0 })
		{
			std::stringbuf file(bytes);
			bool loaded = true;

			answer(button, kind);
			try
			{
				t_editor_adventure_map again(file);

				check(std::as_const(again).get_editor_object(id).get_name() == name && type_of(std::as_const(again).get_editor_object(id)) == new_type, "The object has another type.");
			}
			catch (t_editor_adventure_map::t_load_failure const&)
			{
				loaded = false;
			}
			check(session.player.isDone(), "Nobody asked about the type.");
			// As in the original, a map cannot do without the object.
			check(loaded == (button == IDYES || button == IDC_YES_ALL), "Wrong answer to the question.");
		}

		// The palettes and brushes only say it.
		for (auto source : { k_adv_object_source_palette, k_adv_object_source_brush })
		{
			session.player.then([&kind](Dialog& box) {
				bool said = false;

				for (auto* child : box.children())
					said = said || child->text().find(kind) != std::string::npos;
				check(said && !box.find(IDCANCEL), "Another message.");
				press(box, IDOK);
			});
			check(ask_bad_type(old_type, new_type, "model", source) == k_bad_type_change_all, "The palette did not take the type.");
		}
		check(ask_bad_type(old_type, new_type, "model", k_adv_object_source_paste_test) == k_bad_type_change_all
		      && ask_bad_type(old_type, new_type, "model", k_adv_object_source_drag) == k_bad_type_skip && session.player.isDone(),
		      "A silent source asked.");
	}
}

static editor_test::t_test const test("map_pages", [] {
	order_pages();
	name_map();
	win_and_lose();
	rank_artifact();
	reward_obelisks();
	set_players();
	allow_heroes();
	tell_story();
	describe_campaign();
	change_type();
});
