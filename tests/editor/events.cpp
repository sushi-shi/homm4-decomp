// The Events pages of armies, heroes, garrisons, towns, buildings and maps, with the dialogs of their events.
#include "precompiled.h"

#include "editor_test.h"

#include <filesystem>
#include <iostream>
#include <utility>
#include <vector>

#include "campaign_editor_strings.h"
#include "campaign_io.h"
#include "complex_scriptable_event_category.h"
#include "edit_context.h"
#include "edit_event.h"
#include "editor_army.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_prison.h"
#include "editor_town.h"
#include "editor_windmill.h"
#include "map_size.h"
#include "objects.h"
#include "platform/file.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;
	using editor_test::tab;

	// The window shows what a command throws in a message box, over which the script goes on. So it is told here.
	void check(bool ok, std::string const& description)
	{
		if (!ok)
			std::cerr << description << '\n';
		editor_test::check(ok, description);
	}

	// The list that the category of an Events page shows.
	Dialog& shown_list(Page& page)
	{
		Dialog* shown = nullptr;

		for (auto* control : page.children())
			if (control->kind() == Kind::Panel && control->isVisible())
			{
				check(!shown, "Two lists of events are in one place.");
				shown = static_cast<Dialog*>(control);
			}
		check(shown, "The page shows no list.");
		return *shown;
	}

	Dialog& turn_to(Page& page, i32 category)
	{
		choose(page, IDC_EVENT_CATEGORY, category);
		return shown_list(page);
	}

	List& list_of(Dialog& panel)
	{
		return panel.get<List>(panel.find(IDC_TIMED_EVENT_LIST) ? IDC_TIMED_EVENT_LIST : IDC_EVENT_LIST);
	}

	std::vector<std::string> rows(Dialog& panel)
	{
		std::vector<std::string> texts;

		for (i32 i = 0; i < list_of(panel).count(); ++i)
			texts.push_back(list_of(panel).itemText(i));
		return texts;
	}

	std::string row(i32 day, std::string const& name)
	{
		return replace_keywords(k_timed_event_description_fmt_str, "%day", std::to_string(day), "%event_name", name);
	}

	void check_buttons(Dialog& panel, bool selected, bool any)
	{
		check(panel.control(IDC_EDIT_BUTTON).isEnabled() == selected && panel.control(IDC_REMOVE_BUTTON).isEnabled() == selected
		      && panel.control(IDC_REMOVE_ALL_BUTTON).isEnabled() == any, "The buttons do not fit the list.");
	}

	std::string title(std::string const& kind)
	{
		return replace_keywords(k_object_properties_fmt_str, "%type_name", kind);
	}

	// Players: at least one, and one kind, stay.
	void choose_players(Page& general)
	{
		i32 const last = general.find(IDC_NOBODY_CHECKBOX) ? IDC_NOBODY_CHECKBOX : IDC_TEAL_PLAYER_CHECKBOX;

		for (i32 id = IDC_RED_PLAYER_CHECKBOX; id <= last; ++id)
		{
			check(general.get<Button>(id).check(), "A new event is not for everybody.");
			if (id != IDC_GREEN_PLAYER_CHECKBOX)
				press(general, id);
		}
		press(general, IDC_GREEN_PLAYER_CHECKBOX);
		check(general.get<Button>(IDC_GREEN_PLAYER_CHECKBOX).check(), "The last player could be excluded.");
		press(general, IDC_BLUE_PLAYER_CHECKBOX);
		press(general, IDC_HUMAN_CHECKBOX);
		press(general, IDC_COMPUTER_CHECKBOX);
		check(!general.get<Button>(IDC_HUMAN_CHECKBOX).check() && general.get<Button>(IDC_COMPUTER_CHECKBOX).check(),
		      "Both kinds of players could be excluded.");
	}

	template <class t_event>
	void check_players(t_event const& event)
	{
		check(event.get_players().count() == 2 && event.get_players()[k_player_green] && event.get_players()[k_player_blue],
		      "Wrong players.");
		check(event.get_player_types().count() == 1 && event.get_player_types()[IDC_COMPUTER_CHECKBOX - IDC_HUMAN_CHECKBOX],
		      "Wrong kinds of players.");
	}

	void fill_effects(Dialog& sheet)
	{
		auto& effects = tab(sheet, IDD_EVENT_EFFECTS);

		check(effects.control(IDC_GOLD_AMOUNT).text() == "0" && effects.radio(IDC_GIVE_GOLD) == 0, "A new event has an effect.");
		type(effects, IDC_EVENT_MESSAGE, "Snow falls.\nAll is still.");
		type(effects, IDC_GOLD_AMOUNT, "500");
		press(effects, IDC_TAKE_GOLD);
		type(effects, IDC_GEMS_AMOUNT, "");
		type(effects, IDC_WOOD_AMOUNT, std::string(effects.get<Edit>(IDC_WOOD_AMOUNT).limit(), '9'));
		effects.control(IDC_ORE_AMOUNT).focus();
		check(effects.control(IDC_WOOD_AMOUNT).text() == std::to_string(get_material_range(k_wood).maximum),
		      "The number was not limited.");
		step(effects, IDC_ORE_SPIN, 5);
	}

	void check_effects(t_editor_discrete_event const& event)
	{
		check(event.get_message() == "Snow falls.\nAll is still.", "Wrong message.");
		check(event.get_materials()[k_gold] == -500 && event.get_materials()[k_wood] == get_material_range(k_wood).maximum
		      && event.get_materials()[k_ore] == 5 && event.get_materials()[k_gems] == 0, "Wrong materials.");
	}

	// What the player does in the dialog of one event.
	using t_fill = std::function<void(Dialog& sheet)>;

	t_fill timed(i32 page_id, std::string const& name, std::string const& day)
	{
		return [=](Dialog& sheet) {
			auto& general = tab(sheet, page_id);

			check(sheet.text() == title(k_timed_event_type_name_str), "Wrong title " + sheet.text());
			type(general, IDC_NAME, name);
			type(general, IDC_FIRST_OCCURRENCE, day);
			press(sheet, IDOK);
		};
	}

	// Timed events, by the day and then as the player likes it. Begins and ends with an empty list.
	void order_by_day(Dialog& panel)
	{
		check(rows(panel).empty(), "Something is in the list already.");
		check_buttons(panel, false, false);
		for (i32 i = 0; i < 4; ++i)
			press(panel, IDC_NEW_BUTTON);
		check(rows(panel) == std::vector{ row(3, "b"), row(5, "a"), row(5, "c"), row(32767, "d") }, "New events are not by day.");
		check(list_of(panel).selected() == 3, "The new event is not selected.");
		check_buttons(panel, true, true);
		check(!list_of(panel).mayMove(0, 1) && list_of(panel).mayMove(1, 2), "Only events of one day can change places.");
		drag(panel, IDC_TIMED_EVENT_LIST, 2, 1);
		check(rows(panel) == std::vector{ row(3, "b"), row(5, "c"), row(5, "a"), row(32767, "d") }, "Dragging had no effect.");

		// Changes nothing, and is not accepted.
		choose(panel, IDC_TIMED_EVENT_LIST, 1);
		press(panel, IDC_EDIT_BUTTON);
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel)[1] == row(5, "c") && list_of(panel).selected() == 1, "Cancel changed an event.");

		// A later day and an earlier one.
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == std::vector{ row(3, "b"), row(5, "a"), row(9, "c"), row(32767, "d") } && list_of(panel).selected() == 2,
		      "The event did not go to its new day.");
		// Retail bug: the search meets the changed event itself, so the event stays.
		list_of(panel).doubleClick();
		check(rows(panel) == std::vector{ row(3, "b"), row(5, "a"), row(2, "c"), row(32767, "d") } && list_of(panel).selected() == 2,
		      "The event found its earlier day.");
		choose(panel, IDC_TIMED_EVENT_LIST, 3);
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == std::vector{ row(1, "d"), row(3, "b"), row(5, "a"), row(2, "c") } && list_of(panel).selected() == 0,
		      "The event did not go to its earlier day.");

		choose(panel, IDC_TIMED_EVENT_LIST, 3);
		panel.root().pressKey({ Key::Delete, 0 });
		check(rows(panel).size() == 3 && list_of(panel).selected() == 2, "The Delete key left the event.");
		press(panel, IDC_REMOVE_BUTTON);
		check(rows(panel) == std::vector{ row(1, "d"), row(3, "b") } && list_of(panel).selected() == 1, "Remove took the wrong event.");
		press(panel, IDC_REMOVE_ALL_BUTTON);
		check(rows(panel).empty(), "Remove All left an event.");
		check_buttons(panel, false, false);
	}

	void script_order_by_day(Script& player, i32 page_id)
	{
		player.then(timed(page_id, "a", "5"));
		player.then(timed(page_id, "b", "3"));
		player.then(timed(page_id, "c", "5"));
		player.then([=](Dialog& sheet) {
			auto& general = tab(sheet, page_id);

			check(general.control(IDC_NAME).text() == k_default_timed_event_name_str.get()
			      && general.control(IDC_FIRST_OCCURRENCE).text() == "1" && general.radio(IDC_NEVER_RECUR) == 0
			      && !general.control(IDC_RECURRENCE_INTERVAL).isEnabled(), "A new event does not begin with day 1, once.");
			type(general, IDC_NAME, " ");
			check(!sheet.control(IDOK).isEnabled(), "An event could be left without a name.");
			type(general, IDC_NAME, "d");
			check(sheet.control(IDOK).isEnabled(), "OK stays disabled.");
			type(general, IDC_FIRST_OCCURRENCE, "99999");
			general.control(IDC_NAME).focus();
			check(general.control(IDC_FIRST_OCCURRENCE).text() == "32767", "The day was not limited.");
			press(general, IDC_RECUR);
			check(general.control(IDC_RECURRENCE_INTERVAL).text() == "1", "The interval does not begin with one day.");
			type(general, IDC_RECURRENCE_INTERVAL, "0");
			press(general, IDC_NEVER_RECUR);
			check(general.control(IDC_RECURRENCE_INTERVAL).text().empty()
			      && !general.control(IDC_RECURRENCE_INTERVAL_SPIN).isEnabled(), "An event without a recurrence has an interval.");
			press(sheet, IDOK);
		});
		player.then([](Dialog& sheet) { press(sheet, IDOK); });
		player.then([=](Dialog& sheet) {
			type(tab(sheet, page_id), IDC_FIRST_OCCURRENCE, "8");
			press(sheet, IDCANCEL);
		});
		player.then(timed(page_id, "c", "9"));
		player.then(timed(page_id, "c", "2"));
		player.then(timed(page_id, "d", "1"));
	}

	t_fill named(i32 page_id, t_external_string const& kind, std::string const& name)
	{
		return [=, &kind](Dialog& sheet) {
			auto& general = tab(sheet, page_id);

			check(sheet.text() == title(kind), "Wrong title " + sheet.text());
			type(general, IDC_NAME, name);
			press(sheet, IDOK);
		};
	}

	// Events by name. Begins and ends with an empty list.
	void script_order_by_name(Script& player, i32 page_id, t_external_string const& kind)
	{
		for (auto const* name : { "cold", "Ash", "Eve", "ASH", "Zinc", "Aa", "A" })
			player.then(named(page_id, kind, name));
	}

	void order_by_name(Dialog& panel)
	{
		using t_rows = std::vector<std::string>;

		check(rows(panel).empty(), "Something is in the list already.");
		check_buttons(panel, false, false);
		for (i32 i = 0; i < 3; ++i)
			press(panel, IDC_NEW_BUTTON);
		check(rows(panel) == t_rows{ "Ash", "cold", "Eve" } && list_of(panel).selected() == 2, "New events are not by name.");
		choose(panel, IDC_EVENT_LIST, 0);
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == t_rows{ "ASH", "cold", "Eve" }, "The new spelling does not show.");
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == t_rows{ "cold", "Eve", "Zinc" } && list_of(panel).selected() == 2, "The event is not at its new name.");
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == t_rows{ "Aa", "cold", "Eve" } && list_of(panel).selected() == 0, "The event is not at its earlier name.");
		// Retail bug: the search meets the changed event itself, so the event stays.
		choose(panel, IDC_EVENT_LIST, 1);
		press(panel, IDC_EDIT_BUTTON);
		check(rows(panel) == t_rows{ "Aa", "A", "Eve" } && list_of(panel).selected() == 1, "The event found its earlier name.");
		panel.root().pressKey({ Key::Delete, 0 });
		press(panel, IDC_REMOVE_ALL_BUTTON);
		check(rows(panel).empty(), "Remove All left an event.");
		check_buttons(panel, false, false);
	}

	// Fills in everything that the kind of event has.
	void script_whole_event(Script& player, i32 page_id, t_external_string const& kind)
	{
		player.then([=, &kind](Dialog& sheet) {
			auto& general = tab(sheet, page_id);
			bool const has_effects = &kind != &k_continuous_event_type_name_str;

			check(sheet.text() == title(kind), "Wrong title " + sheet.text());
			check(dynamic_cast<Sheet&>(sheet).pages().size() == (has_effects ? 3 : 2), "Wrong pages for " + sheet.text());
			if (general.find(IDC_NAME))
				type(general, IDC_NAME, "Winter");
			if (general.find(IDC_FIRST_OCCURRENCE))
			{
				type(general, IDC_FIRST_OCCURRENCE, "7");
				press(general, IDC_RECUR);
				step(general, IDC_RECURRENCE_INTERVAL_SPIN, 6);
			}
			if (general.find(IDC_RED_PLAYER_CHECKBOX))
				choose_players(general);
			if (general.find(IDC_RUN_ONLY_DURING_OWNERS_TURN))
				press(general, IDC_RUN_ONLY_DURING_OWNERS_TURN);
			if (has_effects)
				fill_effects(sheet);
			check(!tab(sheet, IDD_EVENT_SCRIPT).find(IDC_PANE), "The panel of the script is not in its place.");
			press(sheet, IDOK);
		});
	}

	void check_days(t_editor_timed_event const& event)
	{
		check(event.get_name() == "Winter" && event.get_first_occurrence() == 7 && event.get_recurrence_interval() == 7,
		      "Wrong days of the event.");
	}

	// All four lists of an object. The objects of all four classes have the same functions for their events.
	void script_object_events(Script& player, i32 page_id)
	{
		player.then([page_id](Dialog& sheet) {
			auto& page = tab(sheet, page_id);

			check(page.get<Combo>(IDC_EVENT_CATEGORY).count() == k_event_category_count
			      && page.get<Combo>(IDC_EVENT_CATEGORY).selected() == k_event_category_built_in, "Wrong categories.");
			auto& built_in = shown_list(page);

			check(list_of(built_in).count() >= 3 && !built_in.control(IDC_EDIT_BUTTON).isEnabled(), "Wrong built-in events.");
			choose(built_in, IDC_EVENT_LIST, list_of(built_in).count() - 1);
			press(built_in, IDC_EDIT_BUTTON);
			order_by_day(turn_to(page, k_event_category_timed));
			press(shown_list(page), IDC_NEW_BUTTON);
			order_by_name(turn_to(page, k_event_category_triggerable));
			press(shown_list(page), IDC_NEW_BUTTON);
			order_by_name(turn_to(page, k_event_category_continuous));
			press(shown_list(page), IDC_NEW_BUTTON);
			check(rows(turn_to(page, k_event_category_timed)) == std::vector{ row(7, "Winter") }, "Another category lost the event.");
			press(sheet, IDOK);
		});
		script_whole_event(player, IDD_OWNABLE_BUILT_IN_EVENT, k_built_in_event_type_name_str);
		script_order_by_day(player, IDD_OWNABLE_TIMED_EVENT);
		script_whole_event(player, IDD_OWNABLE_TIMED_EVENT, k_timed_event_type_name_str);
		script_order_by_name(player, IDD_OWNABLE_TRIGGERABLE_EVENT, k_triggerable_event_type_name_str);
		script_whole_event(player, IDD_OWNABLE_TRIGGERABLE_EVENT, k_triggerable_event_type_name_str);
		script_order_by_name(player, IDD_OWNABLE_CONTINUOUS_EVENT, k_continuous_event_type_name_str);
		script_whole_event(player, IDD_OWNABLE_CONTINUOUS_EVENT, k_continuous_event_type_name_str);
	}

	template <class t_object>
	void check_object_events(t_object const& object, i32 built_in_count)
	{
		auto const& built_in = object.get_built_in_event(built_in_count - 1);

		check_players(built_in);
		check_effects(built_in);
		check(object.get_built_in_event(0).get_message().empty(), "The wrong built-in event changed.");
		check(object.get_timed_events().size() == 1 && object.get_triggerable_events().size() == 1
		      && object.get_continuous_events().size() == 1, "Events are missing.");
		check_days(object.get_timed_events()[0]);
		check_players(object.get_timed_events()[0]);
		check_effects(object.get_timed_events()[0]);
		check(object.get_triggerable_events()[0].get_name() == "Winter", "The triggerable event has another name.");
		check_players(object.get_triggerable_events()[0]);
		check_effects(object.get_triggerable_events()[0]);
		auto const& continuous = object.get_continuous_events()[0];

		check(continuous.get_name() == "Winter" && !continuous.get_run_only_during_owners_turn(), "Wrong continuous event.");
		check_players(continuous);
	}

	template <class t_object>
	void check_no_events(t_object const& object)
	{
		check(object.get_timed_events().empty() && object.get_triggerable_events().empty() && object.get_continuous_events().empty(),
		      "Undo left events.");
	}

	bool knows_event(editor::t_editor_window& window, std::string const& name)
	{
		auto const& names = window.current()->map().get_triggerable_event_names();

		return names.find(name) != names.end();
	}

	// The events of an object that is on the map itself, through the command, the file and Undo.
	template <class t_object, class t_events>
	void edit_events_of(editor_test::t_session& session, i32 id, i32 page_id, i32 built_in_count, t_events const& events_of)
	{
		auto& window = session.window;

		script_object_events(session.player, page_id);
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The dialog did not open.");
		check_object_events(events_of(editor_test::object_of<t_object>(*window.current(), id)), built_in_count);
		check_object_events(events_of(editor_test::object_of<t_object>(*editor_test::reread(*window.current()), id)), built_in_count);
		// The original does not ask a prisoner for events either.
		check(knows_event(window, "winter") == (page_id != IDD_HERO_EVENTS), "The map knows the wrong events.");
		check(window.command(ID_EDIT_UNDO), "Nothing to undo.");
		check_no_events(events_of(editor_test::object_of<t_object>(*window.current(), id)));

		// Looking at the lists is no change: what was undone can still be done again.
		window.view().select(id);
		session.player.then([page_id](Dialog& sheet) {
			for (i32 i = 0; i < k_event_category_count; ++i)
				turn_to(tab(sheet, page_id), i);
			press(sheet, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && window.command(ID_EDIT_REDO), "An object without a change was remembered.");
		check_object_events(events_of(editor_test::object_of<t_object>(*window.current(), id)), built_in_count);
	}

	template <class t_object>
	t_object const& itself(t_object const& object)
	{
		return object;
	}

	void edit_object_events()
	{
		{
			editor_test::t_session session;

			session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
			check(session.window.command(ID_FILE_NEW), "There is no new map.");
			auto& document = *session.window.current();
			i32 const middle = document.map().get_size() / 2;
			i32 const id = editor::place_object(document, std::make_unique<t_editor_army>(), { middle, middle, 0 });

			check(id != -1, "There is no room for an army.");
			session.window.view().select(id);
			edit_events_of<t_editor_army>(session, id, IDD_ARMY_EVENTS, 3, itself<t_editor_army>);
		}
		{
			editor_test::t_session session;
			i32 const id = editor_test::place_new<t_editor_ownable_garrisoned_adv_object>(session);

			edit_events_of<t_editor_garrisoned_adv_object>(session, id, IDD_GARRISON_EVENTS, 4, itself<t_editor_garrisoned_adv_object>);
		}
		{
			editor_test::t_session session;
			i32 const id = editor_test::place_new<t_editor_town>(session);

			edit_events_of<t_editor_town_base>(session, id, IDD_TOWN_EVENTS, 4, itself<t_editor_town_base>);
		}
		{
			editor_test::t_session session;
			i32 const id = editor_test::place_new<t_editor_random_town>(session);

			edit_events_of<t_editor_town_base>(session, id, IDD_TOWN_EVENTS, 4, itself<t_editor_town_base>);
		}
		{
			editor_test::t_session session;
			i32 const id = editor_test::place_new<t_editor_prison>(session);

			edit_events_of<t_editor_prison>(session, id, IDD_HERO_EVENTS, 3,
			                                [](t_editor_prison const& prison) -> t_editor_hero const& { return prison.get_hero(); });
		}
	}

	// A building has one list, of the events that scripts trigger.
	void edit_building_events()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 const id = editor_test::place_new<t_editor_windmill>(session);

		session.player.then([](Dialog& sheet) {
			auto& panel = tab(sheet, IDD_OWNABLE_SCRIPTABLE_EVENTS).get<Dialog>(IDD_OWNABLE_SCRIPTABLE_EVENT_LIST);

			order_by_name(panel);
			press(panel, IDC_NEW_BUTTON);
			press(sheet, IDOK);
		});
		script_order_by_name(session.player, IDD_OWNABLE_TRIGGERABLE_EVENT, k_triggerable_event_type_name_str);
		script_whole_event(session.player, IDD_OWNABLE_TRIGGERABLE_EVENT, k_triggerable_event_type_name_str);
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The windmill's dialog did not open.");
		auto const again = editor_test::reread(*window.current());
		auto const& events = editor_test::object_of<t_editor_windmill>(*again, id).get_triggerable_events();

		check(events.size() == 1 && events[0].get_name() == "Winter" && knows_event(window, "winter"), "The windmill lost its event.");
		check_players(events[0]);
		check_effects(events[0]);
		check(window.command(ID_EDIT_UNDO)
		      && editor_test::object_of<t_editor_windmill>(*window.current(), id).get_triggerable_events().empty()
		      && !knows_event(window, "winter"), "Undo left the windmill's event.");
	}

	void edit_map_events()
	{
		enum : i32 { k_timed, k_triggerable, k_continuous, k_placed };
		editor_test::t_session session;
		auto& window = session.window;
		auto& player = session.player;

		player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_FILE_NEW), "There is no new map.");
		player.then([](Dialog& sheet) {
			auto& page = tab(sheet, IDD_MAP_PROPERTIES_EVENTS);

			check(page.get<Combo>(IDC_EVENT_CATEGORY).count() == 4 && page.get<Combo>(IDC_EVENT_CATEGORY).selected() == k_timed,
			      "Wrong categories.");
			order_by_day(shown_list(page));
			press(shown_list(page), IDC_NEW_BUTTON);
			for (i32 category : { k_triggerable, k_continuous, k_placed })
			{
				order_by_name(turn_to(page, category));
				press(shown_list(page), IDC_NEW_BUTTON);
			}
			press(sheet, IDOK);
		});
		script_order_by_day(player, IDD_GLOBAL_TIMED_EVENT);
		script_whole_event(player, IDD_GLOBAL_TIMED_EVENT, k_timed_event_type_name_str);
		script_order_by_name(player, IDD_GLOBAL_CUSTOM_EVENT, k_triggerable_event_type_name_str);
		script_whole_event(player, IDD_GLOBAL_CUSTOM_EVENT, k_triggerable_event_type_name_str);
		script_order_by_name(player, IDD_GLOBAL_CUSTOM_EVENT, k_continuous_event_type_name_str);
		script_whole_event(player, IDD_GLOBAL_CUSTOM_EVENT, k_continuous_event_type_name_str);
		script_order_by_name(player, IDD_GLOBAL_PLACED_EVENT, k_placed_event_type_name_str);
		script_whole_event(player, IDD_GLOBAL_PLACED_EVENT, k_placed_event_type_name_str);
		check(window.command(ID_CAMPAIGN_MAP_PROPERTIES) && player.isDone(), "The map's dialog did not open.");
		auto const again = editor_test::reread(*window.current());
		auto const& map = again->map();

		check(map.get_timed_events().size() == 1 && map.get_triggerable_events().size() == 1 && map.get_continuous_events().size() == 1
		      && map.get_placed_events().size() == 1, "The map lost events.");
		check_days(map.get_timed_events()[0]);
		check_players(map.get_timed_events()[0]);
		check_effects(map.get_timed_events()[0]);
		check(map.get_triggerable_events()[0].get_name() == "Winter", "Wrong triggerable event.");
		check_effects(map.get_triggerable_events()[0]);
		check(map.get_continuous_events()[0].get_name() == "Winter", "Wrong continuous event.");
		check(map.get_placed_events()[0].get_name() == "Winter", "Wrong placed event.");
		check_players(map.get_placed_events()[0]);
		check_effects(map.get_placed_events()[0]);
		check(knows_event(window, "winter"), "The map does not know the new event.");
		check(window.command(ID_EDIT_UNDO) && window.current()->map().get_timed_events().empty() && !knows_event(window, "winter"),
		      "Undo left the map's events.");
	}

	// The script of an event. A script that lacks something keeps the player on its page.
	void edit_script()
	{
		editor_test::t_session session;
		auto& player = session.player;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context const context(document);
		t_editor_global_triggerable_event event;

		event.set_message("The first line.\nThe second line.");
		player.then([](Dialog& dialog) {
			auto& sheet = dynamic_cast<Sheet&>(dialog);
			auto& script = turnToPage(sheet, IDD_EVENT_SCRIPT);
			auto& pane = script.get<Dialog>(IDD_SCRIPT_ACTION_PANE);
			auto& kinds = pane.get<Combo>(IDC_ACTION_TYPE);

			choose(pane, IDC_ACTION_TYPE, kinds.itemWith(k_script_give_materials));
			turnToPage(sheet, IDD_EVENT_EFFECTS);
			check(sheet.activePage() == &script, "The player left a script that is not complete.");
			press(sheet, IDOK);
			check(sheet.activePage() == &script, "OK took a script that is not complete.");
			choose(pane, IDC_ACTION_TYPE, kinds.itemWith(k_script_lose));
			auto& effects = turnToPage(sheet, IDD_EVENT_EFFECTS);

			check(sheet.activePage() == &effects, "A complete script keeps the player.");
			check(effects.control(IDC_EVENT_MESSAGE).text() == "The first line.\r\nThe second line.", "Wrong ends of the lines.");
			// This is how the window gives the text back.
			type(effects, IDC_EVENT_MESSAGE, "The first line.\r\n\r\nThe last line.");
			press(sheet, IDOK);
		});
		for (i32 i = 0; i < 2; ++i)
			player.then([](Dialog& message) {
				check(message.text() != title(k_triggerable_event_type_name_str), "The incomplete script was not refused.");
				press(message, IDOK);
			});
		check(editor::edit_event(event, k_script_context_global, context) && player.isDone(), "The event did not change.");
		check(event.get_script().get_type() == k_script_lose && event.get_message() == "The first line.\n\nThe last line.",
		      "The event has another script or message.");
		player.then([](Dialog& sheet) {
			auto& kinds = turnToPage(sheet, IDD_EVENT_SCRIPT).get<Dialog>(IDD_SCRIPT_ACTION_PANE).get<Combo>(IDC_ACTION_TYPE);

			check(kinds.selectedData(-1) == k_script_lose, "The dialog shows another script.");
			press(sheet, IDOK);
		});
		check(!editor::edit_event(event, k_script_context_global, context), "OK changed the event.");
	}

	// Every event of the installed maps shows in its dialog, and OK on all pages leaves it as it is.
	class t_opener
	{
	public:
		t_opener(Script& player, t_edit_script_context_info const& context, i32& count)
			: m_player(player), m_context(context), m_count(count)
		{
		}

		template <class t_event>
		void operator()(t_event const& event, t_script_context where)
		{
			t_event copy = event;

			m_player.then([](Dialog& sheet) {
				for (auto* page : dynamic_cast<Sheet&>(sheet).pages())
					turnToPage(sheet, page->id());
				press(sheet, IDOK);
			});
			check(!editor::edit_event(copy, where, m_context), "Looking at an event changed it.");
			++m_count;
		}

		template <class t_object>
		void all_of(t_object const& object, i32 built_in_count, t_script_context where)
		{
			// Most objects have nothing in these.
			for (i32 i = 0; i < built_in_count; ++i)
				if (!(object.get_built_in_event(i) == t_editor_ownable_built_in_event()))
					(*this)(object.get_built_in_event(i), t_object::get_script_context(i));
			each(object.get_timed_events(), where);
			each(object.get_triggerable_events(), where);
			each(object.get_continuous_events(), where);
		}

		void each(auto const& events, t_script_context where)
		{
			for (auto const& event : events)
				(*this)(event, where);
		}

	private:
		Script& m_player;
		t_edit_script_context_info const& m_context;
		i32& m_count;
	};

	void open_installed_events()
	{
		editor_test::t_session session;
		i32 count = 0;

		for (auto const& entry : std::filesystem::recursive_directory_iterator(platform::installed_maps()))
		{
			if (entry.path().extension() != ".h4c")
				continue;
			editor::t_document document(editor::open_campaign(entry.path().string()));

			for (i32 position = 0; position < document.campaign().get_map_count(); ++position)
			{
				document.select(position);
				editor::t_edit_context const context(document);
				t_opener open(session.player, context, count);
				auto const& map = std::as_const(document).map();

				open.each(map.get_timed_events(), k_script_context_global);
				open.each(map.get_triggerable_events(), k_script_context_global);
				open.each(map.get_continuous_events(), k_script_context_global);
				open.each(map.get_placed_events(), k_script_context_adv_object);
				for (i32 id = map.get_first_object_id(); id != -1; id = map.get_next_object_id(id))
				{
					auto const& object = map.get_editor_object(id);

					if (auto const* army = dynamic_cast<t_editor_abstract_scriptable_army const*>(&object))
						open.all_of(*army, k_army_scriptable_event_count, k_script_context_army);
					if (auto const* hero = dynamic_cast<t_editor_abstract_scriptable_hero const*>(&object))
						open.all_of(*hero, k_hero_scriptable_event_count, k_script_context_hero);
					if (auto const* garrison = dynamic_cast<t_editor_garrisoned_adv_object const*>(&object))
						open.all_of(*garrison, k_garrison_scriptable_event_count, k_script_context_garrison);
					if (auto const* town = dynamic_cast<t_editor_town_base const*>(&object))
						open.all_of(*town, k_town_scriptable_event_count, k_script_context_town);
					if (auto const* building = dynamic_cast<t_editor_ownable_scriptable_stationary_adv_object const*>(&object))
						open.each(building->get_triggerable_events(), building->get_script_context());
				}
			}
		}
		std::cout << count << " events of the installed maps\n";
		check(count > 100, "The installed maps have more events.");
	}
}

static editor_test::t_test const test("events", [] {
	edit_object_events();
	edit_building_events();
	edit_map_events();
	edit_script();
	open_installed_events();
});
