// The dialogs of the objects that have a class of their own: what a quest asks, what a school teaches, what a random object
// is tied to, how strong a random monster is, and the names of gateways and markers.
#include "precompiled.h"

#include "editor_test.h"

#include <algorithm>
#include <sstream>

#include "adv_object_model.h"
#include "adv_object_model_cache.h"
#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette_metagroup.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_event_category.h"
#include "creature_traits.h"
#include "editor_adv_object_io.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adventure_map.h"
#include "editor_carryover_hero.h"
#include "editor_conservatory.h"
#include "editor_creature_dwelling.h"
#include "editor_deletion_marker.h"
#include "editor_gateway.h"
#include "editor_obelisk_marker.h"
#include "editor_outpost.h"
#include "editor_placed_event_trigger.h"
#include "editor_quest_origin_site.h"
#include "editor_random_altar.h"
#include "editor_random_monster.h"
#include "editor_random_temple.h"
#include "editor_school_of_magic.h"
#include "editor_script_expression_subtypes.h"
#include "editor_shrine.h"
#include "editor_stationary_adv_object.h"
#include "map_size.h"
#include "objects.h"
#include "random_monster_experience.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;
	using editor_test::object_of;
	using editor_test::t_session;

	// The object as a map's file has it.
	std::string written(t_editor_adv_object const& object)
	{
		std::stringbuf file;

		check(write_editor_adv_object(file, object), "The object cannot be written.");
		return file.str();
	}

	void check_words(Dialog const& dialog)
	{
		check(!dialog.text().starts_with('%') && dialog.text().find("%type_name") == std::string::npos
		      && dialog.text().find("%Type_name") == std::string::npos, "The title has a placeholder: " + dialog.text());
		for (auto const* control : dialog.children())
			if (auto const* panel = dynamic_cast<Dialog const*>(control); panel && !dynamic_cast<Page const*>(control))
				check_words(*panel);
			else
				check(!control->text().starts_with('%'), "A control without words: " + control->text());
	}

	using t_step = std::function<void(Dialog& dialog)>;

	// Goes through the selected object's dialog four times: Cancel after the changes, OK without any, OK after them, and
	// then Undo. Gives the object as it comes back from the file. The steps leave the dialog open.
	template <class t_object>
	std::unique_ptr<t_object> change(t_session& session, i32 id, t_step const& steps)
	{
		auto& window = session.window;
		auto& document = *window.current();
		auto const now = [&] { return written(object_of<t_object>(document, id)); };
		auto const before = now();
		bool const modified = document.modified();

		session.player.then([&](Dialog& dialog) {
			check_words(dialog);
			steps(dialog);
			press(dialog, IDCANCEL);
		});
		check(window.command(ID_EDIT_PROPERTIES) && now() == before, "Cancel changed the object.");
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(window.command(ID_EDIT_PROPERTIES) && now() == before && document.modified() == modified,
		      "OK alone changed the object.");
		session.player.then([&](Dialog& dialog) {
			steps(dialog);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The dialog did not open.");
		auto const after = now();
		auto again = editor_test::reread(document);
		auto const& result = object_of<t_object>(*again, id);

		check(after != before, "OK did not change the object.");
		check(written(result) == after, "The object comes back from the file as another one.");
		check(window.command(ID_EDIT_UNDO) && now() == before, "Undo did not bring the object back.");
		check(window.command(ID_EDIT_REDO) && now() == after, "Redo did not change the object again.");
		check(window.command(ID_EDIT_UNDO), "The object cannot be undone twice.");
		auto copy = editor::copy_object(result);

		return std::unique_ptr<t_object>(dynamic_cast<t_object*>(copy.release()));
	}

	i32 count_names(t_editor_name_set const& names)
	{
		i32 count = 0;

		for (auto name = names.begin(); name != names.end(); ++name)
			++count;
		return count;
	}

	// Puts an object into the scenario that the window shows, and selects it.
	i32 place(t_session& session, std::unique_ptr<t_editor_adv_object> object)
	{
		auto& document = *session.window.current();
		i32 const middle = document.map().get_size() / 2;
		i32 id = editor::place_object(document, std::move(object), { middle, middle, 0 });

		check(id != -1, "The object has no room.");
		session.window.view().select(id);
		return id;
	}

	// One of the palettes.
	template <class t_object>
	i32 add_new(t_session& session)
	{
		t_adv_object_palette_metagroup groups;

		check(editor::load_palettes(groups), "The game has no object palettes.");
		for (i32 group = 0; group < groups.get_group_count(); ++group)
			for (i32 i = 0; i < groups.get_group(group).get_palette_count(); ++i)
			{
				auto& palette = groups.get_group(group).get_palette(i);

				for (i32 index = 0; index < palette.get_object_count(); ++index)
				{
					if (dynamic_cast<t_object const*>(&palette.get_object(index)))
						return place(session, editor::copy_object(palette.get_object(index)));
				}
			}
		throw std::runtime_error("No palette has such an object.");
	}

	// Adds an event on the Events page, which has tests of its own, through the command, the file and Undo.
	template <class t_object>
	void add_event(t_session& session, i32 id, i32 page_id)
	{
		auto& window = session.window;
		auto const count = [id](editor::t_document const& document) {
			auto const& events = object_of<t_object>(document, id).get_triggerable_events();

			return std::count_if(events.begin(), events.end(), [](auto const& event) { return event.get_name() == "Winter"; });
		};

		window.view().select(id);
		session.player.then([page_id](Dialog& sheet) {
			auto& page = editor_test::tab(sheet, page_id);

			check_words(page);
			if (page.find(IDC_EVENT_CATEGORY))
				choose(page, IDC_EVENT_CATEGORY, k_event_category_triggerable);
			for (auto* control : page.children())
				if (control->kind() == Kind::Panel && control->isVisible())
				{
					press(static_cast<Dialog&>(*control), IDC_NEW_BUTTON);
					break;
				}
			press(sheet, IDOK);
		});
		session.player.then([](Dialog& sheet) {
			type(editor_test::tab(sheet, IDD_OWNABLE_TRIGGERABLE_EVENT), IDC_NAME, "Winter");
			press(sheet, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && session.player.isDone(), "The dialog did not open for an event.");
		check(count(*window.current()) == 1 && count(*editor_test::reread(*window.current())) == 1, "The object has no new event.");
		check(window.command(ID_EDIT_UNDO) && count(*window.current()) == 0, "Undo left the event.");
	}

	Dialog& link_pane(Dialog& dialog)
	{
		return dialog.get<Dialog>(IDD_LINKED_OBJECT_LINK);
	}

	// Only one of the two lists can be used, that of the button that is on.
	void check_link(Dialog& pane, bool town, bool player)
	{
		check(pane.control(IDC_LINK_TOWN_NAME).isEnabled() == town && pane.control(IDC_LINK_PLAYER_COLOR).isEnabled() == player,
		      "A list of links is not as its button says.");
	}

	void link_to_player(Dialog& pane, t_player_color player)
	{
		press(pane, IDC_LINK_PLAYER);
		check_link(pane, false, true);
		choose(pane, IDC_LINK_PLAYER_COLOR, pane.get<Combo>(IDC_LINK_PLAYER_COLOR).itemWith(player));
	}

	// To another of the map's towns, whose name comes back.
	std::string link_to_town(Dialog& pane)
	{
		auto& towns = pane.get<Combo>(IDC_LINK_TOWN_NAME);

		press(pane, IDC_LINK_TOWN);
		check_link(pane, true, false);
		choose(pane, IDC_LINK_TOWN_NAME, towns.selected() == 0 ? towns.count() - 1 : 0);
		return towns.text();
	}

	void check_linked(t_editor_linked_object const& object, t_player_color player)
	{
		check(object.get_link_type() == k_link_player && object.get_linked_player() == player, "The object is not tied to the player.");
	}

	void edit_shrines()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_shrine>(session.window);
		t_spell last = k_spell_none;
		auto shrine = change<t_editor_shrine>(session, id, [&](Dialog& dialog) {
			auto& list = dialog.get<CheckList>(IDC_SPELLS);

			check(dialog.id() == IDD_SHRINE_PROPERTIES && list.count() > 1, "A shrine without spells.");
			for (i32 row = 0; row < list.count(); ++row)
				if (list.check(row))
					toggle(dialog, IDC_SPELLS, row);
			check(list.check(list.count() - 1) == 1, "The last spell can be taken away.");
			toggle(dialog, IDC_SPELLS, 0);
			toggle(dialog, IDC_SPELLS, list.count() - 1);
			check(list.check(0) == 1 && list.check(list.count() - 1) == 0, "The spells are not as they were checked.");
			last = t_spell(list.itemData(0));
		});
		i32 count = 0;

		for (i32 i = k_spell_acid; i < k_spell_count; ++i)
		{
			auto spell = t_spell(i);

			count += is_teachable(spell) && shrine->get_allowed_spells()[spell] && get_spell_level(spell) == shrine->get_spell_level()
			         && get_spell_alignment(spell) == shrine->get_alignment();
		}
		check(count == 1 && shrine->get_allowed_spells()[last], "The shrine has other spells.");

		id = editor_test::open_with<t_editor_random_shrine>(session.window);
		auto random = change<t_editor_random_shrine>(session, id, [](Dialog& dialog) {
			auto& list = dialog.get<CheckList>(IDC_SPELLS);
			i32 left = 0;

			// One of each of the five alignments with magic stays.
			for (i32 row = 0; row < list.count(); ++row)
			{
				if (list.check(row))
					toggle(dialog, IDC_SPELLS, row);
				left += list.check(row);
			}
			check(left == 5, "A random shrine keeps " + std::to_string(left) + " spells.");
			link_to_player(link_pane(dialog), k_player_teal);
		});

		check_linked(*random, k_player_teal);
	}

	// The five levels of an alignment, each with as many spells required as the building has.
	void require_spells(Dialog& pane)
	{
		auto& required = pane.get<CheckList>(IDC_REQUIRED_SPELLS);
		auto& potential = pane.get<CheckList>(IDC_POTENTIAL_SPELLS);
		i32 const counts[] = { 2, 2, 2, 2, 1 };

		for (i32 level = 0; level < 5; ++level)
		{
			choose(pane, IDC_SPELL_LEVEL, level);
			check(required.count() > counts[level] && potential.count() == required.count(), "A level without spells.");
			for (i32 row = 0; row < required.count(); ++row)
				if (required.check(row))
					toggle(pane, IDC_REQUIRED_SPELLS, row);
			// Only as many as it has can be required. What is required is allowed too.
			if (potential.isItemEnabled(0) && potential.check(0))
				toggle(pane, IDC_POTENTIAL_SPELLS, 0);
			for (i32 row = 0; row < counts[level]; ++row)
				toggle(pane, IDC_REQUIRED_SPELLS, row);
			check(potential.check(0) == 1, "A required spell is not allowed.");
			for (i32 row = 0; row < required.count(); ++row)
				check(required.isItemEnabled(row) == (row < counts[level]), "Too many spells can be required.");
		}
		// Without as many as the building has no more can be taken away.
		choose(pane, IDC_SPELL_LEVEL, 0);
		for (i32 row = required.count() - 1; row >= 0; --row)
			if (potential.isItemEnabled(row) && potential.check(row))
				toggle(pane, IDC_POTENTIAL_SPELLS, row);
		i32 left = 0;

		for (i32 row = 0; row < potential.count(); ++row)
		{
			left += potential.check(row);
			check(potential.isItemEnabled(row) == !potential.check(row), "Too few spells can be allowed.");
		}
		check(left == 2 && required.check(0) && required.check(1), "The spells that are left are other ones.");
		// One that is no longer allowed is not required either.
		toggle(pane, IDC_POTENTIAL_SPELLS, 2);
		toggle(pane, IDC_POTENTIAL_SPELLS, 0);
		check(!required.check(0) && required.check(1), "A spell that is not allowed is still required.");
	}

	i32 count_level(t_editor_conservatory_base::t_spell_set const& spells, t_town_type alignment, i32 level)
	{
		i32 count = 0;

		for (i32 i = k_spell_acid; i < k_spell_count; ++i)
			count += spells[i] && is_teachable(t_spell(i)) && get_spell_level(t_spell(i)) == level
			         && get_spell_alignment(t_spell(i)) == alignment;
		return count;
	}

	void edit_conservatories()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_conservatory>(session.window);
		auto fixed = change<t_editor_conservatory>(session, id, [](Dialog& dialog) {
			auto& pane = dialog.get<Dialog>(IDD_CONSERVATORY_SPELLS);

			check(dialog.id() == IDD_CONSERVATORY_PROPERTIES && !pane.control(IDC_SPELL_ALIGNMENT).isEnabled(),
			      "The alignment of a conservatory can be changed.");
			require_spells(pane);
		});

		check(count_level(fixed->get_required_spells(), fixed->get_alignment(), 1) == 1
		      && count_level(fixed->get_potential_spells(), fixed->get_alignment(), 1) == 2
		      && count_level(fixed->get_required_spells(), fixed->get_alignment(), 5) == 1, "The conservatory has other spells.");

		id = editor_test::place_new<t_editor_random_conservatory>(session);
		auto random = change<t_editor_random_conservatory>(session, id, [](Dialog& dialog) {
			auto& pane = dialog.get<Dialog>(IDD_CONSERVATORY_SPELLS);

			choose(pane, IDC_SPELL_ALIGNMENT, k_town_chaos);
			require_spells(pane);
			choose(pane, IDC_SPELL_ALIGNMENT, k_town_might);
			check(pane.get<CheckList>(IDC_REQUIRED_SPELLS).count() == 0, "Might has spells.");
			// A new map has no town.
			check(!link_pane(dialog).control(IDC_LINK_TOWN).isEnabled(), "An object can be tied to no town.");
			link_to_player(link_pane(dialog), k_player_green);
		});

		check_linked(*random, k_player_green);
		check(count_level(random->get_required_spells(), k_town_chaos, 1) == 1
		      && count_level(random->get_required_spells(), k_town_order, 1) == 0, "The random conservatory has other spells.");
	}

	// Goes through all skills: the first ones are always taught, the last ones never.
	void choose_skills(Dialog& dialog, t_editor_school_base const& school)
	{
		auto& list = dialog.get<CheckList>(IDC_SCHOOL_SKILLS);
		i32 const least = school.get_minimum_allowed_skills();
		i32 const most = std::min(school.get_maximum_preferred_skills(), list.count());
		auto const turn = [&](i32 row, i32 state) {
			while (list.check(row) != state)
			{
				i32 const old = list.check(row);

				toggle(dialog, IDC_SCHOOL_SKILLS, row);
				check(list.check(row) != old, "A skill cannot be changed.");
			}
		};

		check(dialog.id() == IDD_SCHOOL_PROPERTIES && list.count() > least, "A school with too few skills.");
		check(dialog.get<Button>(IDI_CHECK_LISTBOX_CHECKED).check() == 1 && dialog.get<Button>(IDI_CHECK_LISTBOX_DISABLED).check() == 2,
		      "The signs are not explained.");
		// From whatever the map has to no skill that is preferred or excluded.
		for (i32 state : { 1, 2 })
			for (i32 row = 0; row < list.count(); ++row)
				if (list.check(row) == state)
					turn(row, 0);
		for (i32 row = 0; row < most; ++row)
			turn(row, 1);
		for (i32 row = 0; row < list.count(); ++row)
			check(list.isItemEnabled(row) == (row < most), "A school can promise more than it teaches.");
		for (i32 row = 0; row < most; ++row)
			turn(row, 0);
		for (i32 row = list.count() - 1; row >= least; --row)
			turn(row, 2);
		for (i32 row = 0; row < list.count(); ++row)
			check(list.isItemEnabled(row) == (row >= least), "A school can have too few skills.");
		turn(list.count() - 1, 0);
		turn(0, 1);
	}

	template <class t_object>
	void edit_school(t_session& session, std::string const& title)
	{
		i32 id = editor_test::open_with<t_object>(session.window);
		auto const& before = object_of<t_object>(*session.window.current(), id);
		i32 const least = before.get_minimum_allowed_skills();
		auto school = change<t_object>(session, id, [&](Dialog& dialog) {
			check(dialog.text() == title, "The school's dialog has the title " + dialog.text());
			choose_skills(dialog, before);
		});

		check(school->get_preferred_skills().count() == 1 && i32(school->get_allowed_skills().count()) == least + 1,
		      "The school teaches other skills.");
	}

	void edit_schools()
	{
		t_session session;

		edit_school<t_editor_magic_university>(session, "Magic University Properties");
		edit_school<t_editor_war_college>(session, "War University Properties");
		edit_school<t_editor_school_of_magic>(session, "School Of Magic Properties");
		edit_school<t_editor_school_of_war>(session, "School Of War Properties");
		edit_school<t_editor_library>(session, "Library Properties");
		edit_school<t_editor_war_institute>(session, "Veteran's Guild Properties");
		edit_school<t_editor_witchs_hut>(session, "Witch's Hut Properties");
		edit_school<t_editor_beastmasters_hut>(session, "Beastmaster's Hut Properties");
	}

	// An altar keeps a skill, and it and a temple can be tied to a town.
	void edit_linked_objects()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_random_altar>(session.window);
		std::string town;
		t_skill_type kept = k_skill_none;
		auto altar = change<t_editor_random_altar>(session, id, [&](Dialog& dialog) {
			auto& list = dialog.get<CheckList>(IDC_SKILLS);
			auto& pane = link_pane(dialog);

			check(dialog.focused() && dialog.focused()->parent() == &pane, "The dialog of the altar does not begin with the link.");
			for (i32 row = 0; row < list.count(); ++row)
				if (!list.check(row))
					toggle(dialog, IDC_SKILLS, row);
			for (i32 row = 1; row < list.count(); ++row)
				toggle(dialog, IDC_SKILLS, row);
			toggle(dialog, IDC_SKILLS, 0);
			check(list.check(0) == 1 && !list.isItemEnabled(0) && list.isItemEnabled(1), "The last skill can be taken away.");
			kept = t_skill_type(list.itemData(0));
			press(pane, IDC_LINK_NONE);
			check_link(pane, false, false);
			if (pane.control(IDC_LINK_TOWN).isEnabled())
				town = link_to_town(pane);
			else
				link_to_player(pane, k_player_orange);
		});

		check(altar->get_allowed_skills().count() == 1 && altar->is_skill_allowed(kept), "The altar has other skills.");
		check(town.empty() || (altar->get_link_type() == k_link_town && altar->get_linked_town_name() == town),
		      "The altar is not tied to the town.");

		id = editor_test::open_with(session.window, [](t_editor_adv_object const& object) {
			return dynamic_cast<t_editor_random_temple const*>(&object) != nullptr;
		});
		auto temple = change<t_editor_random_temple>(session, id, [&](Dialog& dialog) {
			check(dialog.id() == IDD_LINKED_OBJECT_PROPERTIES && dialog.focused()->parent() == &link_pane(dialog),
			      "The dialog of the temple does not begin with the link.");
			link_to_player(link_pane(dialog), k_player_purple);
		});

		check_linked(*temple, k_player_purple);

		// To another town, on the first map that has a shrine tied to one.
		id = editor_test::open_with(session.window, [](t_editor_adv_object const& object) {
			auto const* shrine = dynamic_cast<t_editor_random_shrine const*>(&object);

			return shrine && shrine->get_link_type() == k_link_town;
		});
		auto& map = session.window.current()->map();
		auto const& names = std::as_const(map).get_town_names();
		auto const old = object_of<t_editor_random_shrine>(*session.window.current(), id).get_linked_town_name();
		auto shrine = change<t_editor_random_shrine>(session, id, [&](Dialog& dialog) {
			auto& towns = link_pane(dialog).get<Combo>(IDC_LINK_TOWN_NAME);

			check(towns.count() == count_names(names) && towns.text() == old, "The dialog does not show the town.");
			town = link_to_town(link_pane(dialog));
		});

		check(shrine->get_link_type() == k_link_town && shrine->get_linked_town_name() == town && town != old,
		      "The shrine is not tied to the other town.");

		// Retail bug: the first letters of a town's name are enough for the list.
		dynamic_cast<t_editor_random_shrine&>(map.get_editor_object(id)).set_linked_town_name(old.substr(0, old.size() - 1));
		session.window.view().select(id);
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(session.window.command(ID_EDIT_PROPERTIES)
		      && object_of<t_editor_random_shrine>(*session.window.current(), id).get_linked_town_name().starts_with(old.substr(0, old.size() - 1)),
		      "The shrine lost its town.");
		check(object_of<t_editor_random_shrine>(*session.window.current(), id).get_linked_town_name() != old.substr(0, old.size() - 1),
		      "The shrine is still tied to a town that the map does not have.");
	}

	void edit_names()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_gateway>(session.window);
		auto gateway = change<t_editor_gateway>(session, id, [](Dialog& dialog) {
			auto const& ok = dialog.control(IDOK);
			auto const& name = dialog.control(IDC_NAME);

			press(dialog, IDC_RANDOM_NAME);
			check(ok.isEnabled() && !name.isEnabled() && name.text().empty(), "A random name needs no text.");
			press(dialog, IDC_CUSTOM_NAME);
			check(!ok.isEnabled() && name.hasFocus(), "A name can be empty.");
			type(dialog, IDC_NAME, "  ");
			check(!ok.isEnabled(), "A name can be blank.");
			type(dialog, IDC_NAME, "Lost Way");
			check(ok.isEnabled(), "A name cannot be accepted.");
		});

		check(gateway->get_custom_name() == "Lost Way", "The gateway has another name.");

		id = editor_test::open_with(session.window, [](t_editor_adv_object const& object) {
			auto const* marker = dynamic_cast<t_editor_deletion_marker const*>(&object);

			return marker && !marker->get_marker_name().empty();
		});
		auto marker = change<t_editor_deletion_marker>(session, id, [&](Dialog& dialog) {
			auto& names = dialog.get<Combo>(IDC_DELETION_MARKER_NAME);
			auto const& map = std::as_const(session.window.current()->map());

			check(names.text() == object_of<t_editor_deletion_marker>(*session.window.current(), id).get_marker_name()
			      && names.count() == count_names(map.get_deletion_marker_names()), "The dialog does not show the marker's name.");
			choose(dialog, IDC_DELETION_MARKER_NAME, 0);
			check(names.text() == names.itemText(0), "Choosing a name does not take it.");
			type(dialog, IDC_DELETION_MARKER_NAME, "Bridge");
		});

		check(marker->get_marker_name() == "Bridge", "The marker has another name.");

		id = editor_test::open_with<t_editor_placed_event_trigger>(session.window);
		auto trigger = change<t_editor_placed_event_trigger>(session, id, [&](Dialog& dialog) {
			auto const& map = std::as_const(session.window.current()->map());

			check(dialog.get<Combo>(IDC_EVENT_NAME).count() == count_names(map.get_placed_event_names()),
			      "The placed events of the map are not offered.");
			type(dialog, IDC_EVENT_NAME, "An event to come");
		});

		check(trigger->get_event_name() == "An event to come", "The trigger starts another event.");

		id = editor_test::open_with<t_editor_obelisk_marker>(session.window);
		auto oracle = change<t_editor_obelisk_marker>(session, id, [](Dialog& dialog) {
			for (auto [number, allowed] : { std::pair("65536", false), std::pair("65535", true), std::pair("3000000000", false),
			                                std::pair("4294967297", true), std::pair("", true), std::pair("1234", true) })
			{
				type(dialog, IDC_OBELISK_MARKER_RADIUS, number);
				check(dialog.control(IDOK).isEnabled() == allowed, std::string("Wrong answer to the radius ") + number);
			}
		});

		check(oracle->get_radius() == 1234, "The marker has another radius.");
	}

	void edit_dwelling()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_random_creature_dwelling>(session.window);
		auto dwelling = change<t_editor_random_creature_dwelling>(session, id, [](Dialog& dialog) {
			auto& owner = editor_test::tab(dialog, IDD_RANDOM_DWELLING_OWNER).get<Dialog>(IDD_OWNABLE_OWNER);

			press(owner, IDC_OWNER_PURPLE);
			auto& pane = link_pane(turnToPage(dialog, IDD_RANDOM_DWELLING_LINKAGE));

			check(dialog.focused() && dialog.focused()->parent() == &pane, "The page of the link does not begin with it.");
			check_words(pane);
			link_to_player(pane, k_player_teal);
		});

		check(dwelling->get_owner() == k_player_purple, "The dwelling has another owner.");
		check_linked(*dwelling, k_player_teal);
		add_event<t_editor_random_creature_dwelling>(session, id, IDD_OWNABLE_SCRIPTABLE_EVENTS);
	}

	i32 count_lines(std::string const& text)
	{
		return text.empty() ? 0 : i32(std::count(text.begin(), text.end(), '\n')) + 1;
	}

	// The page of the strength, from the usual one to 100 to 250 PEONs.
	void set_strength(Dialog& dialog)
	{
		auto& page = editor_test::tab(dialog, IDD_RANDOM_MONSTER_STRENGTH);
		auto& minimum = page.control(IDC_MINIMUM_STRENGTH);
		auto& maximum = page.control(IDC_MAXIMUM_STRENGTH);
		auto& armies = page.control(IDC_STRENGTH_CONFIGURATIONS);

		check_words(page);
		if (page.get<Button>(IDC_CUSTOM_STRENGTH).check())
			press(page, IDC_CUSTOM_STRENGTH);
		auto const usual = armies.text();

		check(!minimum.isEnabled() && !page.control(IDC_MAXIMUM_STRENGTH_SPIN).isEnabled() && !usual.empty(),
		      "The usual strength can be changed.");
		press(page, IDC_CUSTOM_STRENGTH);
		check(minimum.isEnabled() && minimum.text() == "1" && maximum.text() == "1" && armies.text().starts_with("1 "),
		      "A strength of one's own does not begin with one.");
		// The number counts when its field loses the focus, and draws the other one along.
		type(page, IDC_MINIMUM_STRENGTH, "300");
		check(maximum.text() == "1", "The number counts before it is complete.");
		type(page, IDC_MAXIMUM_STRENGTH, "250");
		check(minimum.text() == "300", "The minimum went before the maximum was complete.");
		minimum.focus();
		check(minimum.text() == "250" && maximum.text() == "250", "The numbers are in the wrong order.");
		type(page, IDC_MINIMUM_STRENGTH, "");
		maximum.focus();
		check(minimum.text() == "1", "A number can be missing.");
		type(page, IDC_MINIMUM_STRENGTH, "99");
		step(page, IDC_MINIMUM_STRENGTH_SPIN, 1);
		check(minimum.text() == "100" && armies.text() != usual && count_lines(armies.text()) == count_lines(usual),
		      "The arrows do not step the number.");
		// The Enter key accepts the sheet with the number that is being typed.
		minimum.focus();
	}

	void edit_monsters()
	{
		t_session session;
		i32 id = editor_test::open_with(session.window, [](t_editor_adv_object const& object) {
			auto const* monster = dynamic_cast<t_editor_random_monster const*>(&object);

			return monster && monster->get_level() == 1;
		});
		auto monster = change<t_editor_random_monster>(session, id, [](Dialog& dialog) {
			auto& general = editor_test::tab(dialog, IDD_RANDOM_MONSTER_PROPERTIES);
			auto& patrol = general.get<Dialog>(IDD_PATROL_INFO);

			check_words(general);
			if (!patrol.get<Button>(IDC_CUSTOM_PATROL).check())
				press(patrol, IDC_CUSTOM_PATROL);
			press(patrol, IDC_PATROL_WANDER);
			patrol.get<Gauge>(IDC_PATROL_RADIUS_SLIDER).slide(4);
			link_to_player(link_pane(general), k_player_blue);
			set_strength(dialog);
			// All kinds of the level that walk or fly.
			i32 kinds = 0;

			for (i32 i = k_creature_air_elemental; i < k_creature_count; ++i)
				kinds += !is_sea_creature(t_creature_type(i)) && get_traits(t_creature_type(i)).level == 1;
			check(count_lines(turnToPage(dialog, IDD_RANDOM_MONSTER_STRENGTH).control(IDC_STRENGTH_CONFIGURATIONS).text()) == kinds,
			      "The page lists other kinds.");
		});

		check(monster->get_minimum_strength() == 100 && monster->get_maximum_strength() == 250, "The monster has another strength.");
		check(monster->get_patrol_info() && monster->get_patrol_info()->get_type() == t_editor_patrol_info::k_type_wander
		      && monster->get_patrol_info()->get_radius() == 4, "The monster wanders otherwise.");
		check_linked(*monster, k_player_blue);
		add_event<t_editor_random_monster>(session, id, IDD_ARMY_EVENTS);

		id = editor_test::open_with<t_editor_random_random_monster>(session.window);
		auto random = change<t_editor_random_random_monster>(session, id, [](Dialog& dialog) { set_strength(dialog); });

		check(random->get_minimum_strength() == 100 && random->get_maximum_strength() == 250, "The random monster has another strength.");

		add_event<t_editor_random_random_monster>(session, id, IDD_ARMY_EVENTS);

		// The usual strength is that of the third level.
		session.window.view().select(id);
		session.player.then([](Dialog& dialog) {
			auto& page = turnToPage(dialog, IDD_RANDOM_MONSTER_STRENGTH);
			i32 least;
			i32 most;

			if (page.get<Button>(IDC_CUSTOM_STRENGTH).check())
				press(page, IDC_CUSTOM_STRENGTH);
			get_random_monster_experience_range(3, least, most);
			i32 const each = get_traits(k_creature_peasant).experience;
			auto const line = std::to_string(least / each) + "-" + std::to_string(most / each) + " "
			                  + get_creature_name(k_creature_peasant, most / each, false, false);

			check(page.control(IDC_STRENGTH_CONFIGURATIONS).text().find(line) != std::string::npos, "The page does not list " + line);
			// Retail bug: a billion peasants less one are worth more than a number holds.
			press(page, IDC_CUSTOM_STRENGTH);
			type(page, IDC_MAXIMUM_STRENGTH, "999999999");
			page.control(IDC_MINIMUM_STRENGTH).focus();
			i32 const worth = i32(999999999u * u32(each));
			auto const peasants = std::max(1, worth / each);

			check(peasants < 999999999 && page.control(IDC_STRENGTH_CONFIGURATIONS).text().find((peasants > 1 ? "1-" : "")
			      + std::to_string(peasants) + " " + get_creature_name(k_creature_peasant, peasants, false, false)) != std::string::npos,
			      "The page lists other peasants.");
			press(dialog, IDCANCEL);
		});
		check(session.window.command(ID_EDIT_PROPERTIES), "The random monster's dialog did not open.");
	}

	void edit_carryover_hero()
	{
		t_session session;

		// No installed file has two scenarios.
		session.player.then([](Dialog& dialog) {
			press(dialog, IDC_NEW_CAMPAIGN_MULTI_SCENARIO);
			press(dialog, IDOK);
		});
		check(session.window.command(ID_FILE_NEW), "There is no new campaign.");
		add_new<t_editor_carryover_hero>(session);
		session.player.then([](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_CARRYOVER_HERO_PROPERTIES);

			check(page.get<Combo>(IDC_HERO_NAME).count() == 0, "Heroes come over into the first scenario.");
			press(page, IDC_SPECIFIC_HERO);
			type(page, IDC_HERO_NAME, "Tawni");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(session.window.command(ID_EDIT_PROPERTIES) && session.window.command(ID_CAMPAIGN_NEW_SCENARIO)
		      && session.window.current()->position() == 1, "There is no second scenario.");
		i32 id = add_new<t_editor_carryover_hero>(session);
		auto hero = change<t_editor_carryover_hero>(session, id, [&](Dialog& dialog) {
			auto& page = editor_test::tab(dialog, IDD_CARRYOVER_HERO_PROPERTIES);
			auto& names = page.get<Combo>(IDC_HERO_NAME);
			auto const& ok = dialog.control(IDOK);
			auto& patrol = page.get<Dialog>(IDD_PATROL_INFO);

			check_words(page);
			check(!names.isEnabled() && ok.isEnabled() && names.count() == 1, "The heroes of the scenario before are not offered.");
			press(page, IDC_SPECIFIC_HERO);
			check(names.isEnabled() && !ok.isEnabled(), "A certain hero needs no name.");
			press(page, IDC_ANY_HERO);
			check(!names.isEnabled() && ok.isEnabled(), "Any hero needs a name.");
			press(page, IDC_SPECIFIC_HERO);
			type(page, IDC_HERO_NAME, " ");
			check(!ok.isEnabled(), "A hero's name can be blank.");
			choose(page, IDC_HERO_NAME, 0);
			check(ok.isEnabled(), "A hero that is chosen cannot be accepted.");
			choose(page, IDC_OWNER, page.get<Combo>(IDC_OWNER).itemWith(k_player_red));
			press(patrol, IDC_CUSTOM_PATROL);
		});

		check(hero->get_hero_name() == "Tawni" && hero->get_player_color() == k_player_red, "Another hero comes over.");
		check(hero->get_patrol_info() && hero->get_patrol_info()->get_type() == t_editor_patrol_info::k_type_guard,
		      "The hero does not keep guard.");
		add_event<t_editor_carryover_hero>(session, id, IDD_HERO_EVENTS);
	}

	// Turns to a page as the player does, so that the page before takes its fields. The pages for the texts and the scripts are
	// told apart by their titles.
	Dialog& page_of(Dialog& dialog, std::string const& title)
	{
		auto& sheet = dynamic_cast<Sheet&>(dialog);
		auto const& pages = sheet.pages();
		auto page = std::find_if(pages.begin(), pages.end(), [&title](Page* other) { return other->text() == title; });

		check(page != pages.end(), "The quest has no page " + title);
		for (auto* control : sheet.children())
			if (auto* tabs = dynamic_cast<TabStrip*>(control))
				tabs->choose(i32(page - pages.begin()));
		check(sheet.activePage() == *page, "The sheet stays on another page than " + title);
		return **page;
	}

	void write_message(Dialog& dialog, std::string const& title, std::string const& message)
	{
		type(page_of(dialog, title), IDC_QUEST_MESSAGE, message);
	}

	void choose_kind(Dialog& pane, i32 id, i32 kind)
	{
		i32 index = pane.get<Combo>(id).itemWith(kind);

		check(index != -1, "The kind " + std::to_string(kind) + " is not offered.");
		choose(pane, id, index);
	}

	// A script that takes nothing but its kind.
	void write_script(Dialog& dialog, std::string const& title, t_script_action_type kind)
	{
		choose_kind(page_of(dialog, title).get<Dialog>(IDD_SCRIPT_ACTION_PANE), IDC_ACTION_TYPE, kind);
	}

	// The fields of the kind of condition that is chosen.
	Dialog& ask_for_variable(Dialog& page)
	{
		auto& pane = page.get<Dialog>(IDD_BOOLEAN_EXPRESSION_PANE);

		choose_kind(pane, IDC_EXPRESSION_TYPE, k_script_boolean_variable);
		for (auto* control : pane.children())
			if (control->kind() == Kind::Panel)
				return static_cast<Dialog&>(*control);
		throw std::runtime_error("A variable has no fields.");
	}

	// What all quests have.
	void edit_quest(Dialog& dialog, size_t pages)
	{
		auto& sheet = dynamic_cast<Sheet&>(dialog);
		auto& general = editor_test::tab(dialog, IDD_QUEST_SITE_PROPERTIES);

		check(sheet.pages().size() == pages, "A quest has " + std::to_string(sheet.pages().size()) + " pages.");
		check_words(general);
		type(general, IDC_NAME, "The Old Well");
		type(general, IDC_QUEST_LOG_ENTRY, "Bring water.\r\nTwice.");
		write_message(dialog, k_quest_proposal_message_str, "Water, please.");
		write_message(dialog, k_quest_progress_message_str, "Still thirsty.");
		write_script(dialog, k_triggered_script_str, k_script_disable_std_victory_condition);
		type(ask_for_variable(turnToPage(dialog, IDD_QUEST_SITE_CONDITION)), IDC_VARIABLE_NAME, "has_water");
	}

	void check_quest(t_editor_quest_origin_site const& after)
	{
		check(after.get_custom_name() == "The Old Well" && after.get_quest_log_entry() == "Bring water.\nTwice."
		      && after.get_proposal_message() == "Water, please." && after.get_progress_message() == "Still thirsty.",
		      "The quest has other texts.");
		check(after.get_triggered_script().get_type() == k_script_disable_std_victory_condition, "Every visit does something else.");
		check(after.get_completion_condition() == t_editor_script_boolean_variable("has_water"), "The quest has another condition.");
	}

	void edit_quests()
	{
		t_session session;
		i32 id = editor_test::open_with<t_editor_quest_gate>(session.window);
		auto gate = change<t_editor_quest_gate>(session, id, [](Dialog& dialog) { edit_quest(dialog, 5); });

		check_quest(*gate);

		id = editor_test::open_with<t_editor_quest_guard>(session.window);
		auto guard = change<t_editor_quest_guard>(session, id, [](Dialog& dialog) {
			edit_quest(dialog, 7);
			write_message(dialog, k_quest_completion_question_str, "Give the water?");
			write_script(dialog, k_quest_completion_script_str, k_script_win);
		});

		check_quest(*guard);
		check(guard->get_completion_question() == "Give the water?" && guard->get_completion_script().get_type() == k_script_win,
		      "The guard asks or does something else.");

		id = editor_test::open_with<t_editor_seers_hut>(session.window);
		auto hut = change<t_editor_seers_hut>(session, id, [](Dialog& dialog) {
			edit_quest(dialog, 8);
			write_message(dialog, k_quest_completion_question_str, "Give the water?");
			write_script(dialog, k_quest_completion_script_str, k_script_win);
			write_message(dialog, k_quest_completed_message_str, "Thank you.");
		});

		check_quest(*hut);
		check(hut->get_completion_question() == "Give the water?" && hut->get_completed_message() == "Thank you."
		      && hut->get_completion_script().get_type() == k_script_win,
		      "The seer says something else.");
	}

	// A page with a condition that is not complete stays in front, whether the player wants another page or OK.
	void refuse_condition()
	{
		t_session session;

		editor_test::open_with<t_editor_quest_gate>(session.window);
		session.player.then([](Dialog& dialog) {
			auto& sheet = dynamic_cast<Sheet&>(dialog);
			auto& page = editor_test::tab(dialog, IDD_QUEST_SITE_CONDITION);

			type(ask_for_variable(page), IDC_VARIABLE_NAME, "");
			turnToPage(dialog, IDD_QUEST_SITE_PROPERTIES);
			check(sheet.activePage() == &page, "The page let go of a condition without a name.");
			press(dialog, IDOK);
			check(sheet.activePage() == &page, "The sheet took a condition without a name.");
			press(dialog, IDCANCEL);
		});
		for (i32 i = 0; i < 2; ++i)
			session.player.then([](Dialog& message) {
				auto const& parts = message.children();

				check(std::any_of(parts.begin(), parts.end(), [](Control const* part) { return part->text() == k_invalid_script_variable_name_str.get(); }),
				      "The message is another one.");
				press(message, IDOK);
			});
		check(session.window.command(ID_EDIT_PROPERTIES) && session.player.isDone() && !session.window.hasChanges(),
		      "The condition was not refused twice.");
	}

	// Neither the installed maps nor the palettes have an outpost, but the game has its picture.
	void edit_outpost()
	{
		t_session session;
		auto model = get_adv_object_model_cache("castle.Outpost");

		check(model.get().get() && model.get()->get_qualified_type().get() == k_adv_object_outpost, "The game has no outpost.");
		session.player.then([](Dialog& dialog) { press(dialog, IDOK); });
		check(session.window.command(ID_FILE_NEW), "There is no new map.");
		i32 id = place(session, std::make_unique<t_editor_outpost>(model));
		auto outpost = change<t_editor_outpost>(session, id, [](Dialog& dialog) {
			check(dialog.id() == IDD_OWNABLE_PROPERTIES, "The outpost has another dialog.");
			press(dialog.get<Dialog>(IDD_OWNABLE_OWNER), IDC_OWNER_ORANGE);
		});

		check(outpost->get_owner() == k_player_orange, "The outpost has another owner.");
	}
}

static editor_test::t_test const test("objects", [] {
	edit_outpost();
	edit_shrines();
	edit_conservatories();
	edit_schools();
	edit_linked_objects();
	edit_names();
	edit_dwelling();
	edit_monsters();
	edit_carryover_hero();
	edit_quests();
	refuse_condition();
});
