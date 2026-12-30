// What several dialogs share: questions for a line or a number, the choice of artifacts, and the lists of troops.
#include "precompiled.h"

#include "editor_test.h"

#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "edit_context.h"
#include "editor_army.h"
#include "editor_army_troops.h"
#include "editor_creature_stack.h"
#include "editor_obelisk.h"
#include "editor_player_name.h"
#include "editor_prison.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_simple_boolean_expression.h"
#include "editor_sign.h"
#include "editor_windmill.h"
#include "inventory.h"
#include "map_size.h"
#include "prompt.h"
#include "scripts.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;

	void ask()
	{
		editor_test::t_session session;
		std::string text = "Emilia";
		i32 number = 7;

		session.player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_ENTER_STRING && dialog.text() == "Name" && dialog.control(IDC_ENTER_STRING_PROMPT).text() == "Who?"
			      && dialog.control(IDC_ENTER_STRING_TEXT).text() == "Emilia", "Wrong question.");
			type(dialog, IDC_ENTER_STRING_TEXT, "");
			check(!dialog.control(IDOK).isEnabled(), "An empty text was allowed.");
			type(dialog, IDC_ENTER_STRING_TEXT, "Gauldoth");
			press(dialog, IDOK);
		});
		check(editor::enter_text(text, "Name", "Who?", false) && text == "Gauldoth", "The text did not change.");
		session.player.then([](Dialog& dialog) {
			type(dialog, IDC_ENTER_STRING_TEXT, "Waerjak");
			press(dialog, IDCANCEL);
		});
		check(!editor::enter_text(text, "Name", "Who?", true) && text == "Gauldoth", "Cancel changed the text.");
		session.player.then([](Dialog& dialog) {
			type(dialog, IDC_ENTER_STRING_TEXT, "11");
			press(dialog, IDOK);
			check(dialog.control(IDC_ENTER_STRING_TEXT).text() == "11", "The number is gone.");
			type(dialog, IDC_ENTER_STRING_TEXT, "10");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& message) { press(message, IDOK); });
		check(editor::enter_number(number, "Number", "How many?", 1, 10) && number == 10, "Wrong number.");
		check(session.player.isDone(), "A number out of the range was not refused.");
	}

	void choose_artifacts()
	{
		editor_test::t_session session;
		i32 amount = 0;

		session.player.then([](Dialog& dialog) {
			auto& list = dialog.get<List>(IDC_ARTIFACT_LIST);

			check(dialog.control(IDC_CREATE_ARTIFACT_AMOUNT).text() == "1", "The number does not begin with one.");
			choose(dialog, IDC_ARTIFACT_LIST, list.itemWith(k_artifact_scroll));
			type(dialog, IDC_CREATE_ARTIFACT_AMOUNT, "0");
			check(!dialog.control(IDOK).isEnabled(), "No artifacts at all can be chosen.");
			type(dialog, IDC_CREATE_ARTIFACT_AMOUNT, "3");
			press(dialog, IDOK);
			check(dialog.get<List>(IDC_ARTIFACT_LIST).selected() >= 0, "The dialog went with the choice of the spell.");
			press(dialog, IDOK);
		});
		session.player.then([](Dialog& spells) {
			check(spells.id() == IDD_SELECT_SPELL, "No spell was asked for.");
			press(spells, IDCANCEL);
		});
		session.player.then([](Dialog& spells) {
			choose(spells, IDC_SPELLS, 2);
			press(spells, IDOK);
		});
		auto artifact = editor::choose_artifacts(amount);

		check(artifact && artifact->get_type() == k_artifact_scroll && amount == 3, "Wrong artifacts.");
		session.player.then([](Dialog& dialog) {
			check(dialog.text() == k_artifact_dialog_edit_title_str.get() && dialog.control(IDC_CREATE_ARTIFACT_AMOUNT).text() == "3",
			      "The dialog does not begin with what there is.");
			choose(dialog, IDC_ARTIFACT_LIST, dialog.get<List>(IDC_ARTIFACT_LIST).itemWith(k_artifact_adamantine_shield));
			press(dialog, IDOK);
		});
		check(editor::change_artifacts(artifact, amount) && artifact->get_type() == k_artifact_adamantine_shield && amount == 3,
		      "The artifacts did not change.");
		session.player.then([](Dialog& dialog) {
			check(!dialog.control(IDC_CREATE_ARTIFACT_AMOUNT).isVisible(), "One artifact needs no number.");
			press(dialog, IDCANCEL);
		});
		check(!editor::choose_artifact(), "Cancel gave an artifact.");
	}

	void order_troops()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		t_editor_army_troops troops;
		Dialog owner(IDD_SCRIPT_COMBAT_TROOPS);
		auto quantity = [](t_editor_army_troops const& from, i32 slot) {
			auto const* stack = dynamic_cast<t_editor_creature_stack const*>(from.get_stack(slot));

			return stack ? stack->get_quantity() : -1;
		};

		for (i32 slot = 0; slot < 2; ++slot)
		{
			auto stack = std::make_unique<t_editor_creature_stack>();

			stack->set_creature_type(k_creature_air_elemental);
			stack->set_quantity(10 + slot);
			troops.set_stack(slot, std::move(stack));
		}
		editor::t_troops pane(IDD_COMBAT_TROOPS, &troops, context, true);

		editor::place_panel(owner, IDC_PANE, pane);
		session.player.then([&](Dialog&) {
			drag(pane, IDC_ARMY_TROOPS_LIST, 0, 3);
			check(quantity(pane.troops, 0) == 11 && quantity(pane.troops, 3) == 10 && pane.get<List>(IDC_ARMY_TROOPS_LIST).selected() == 3,
			      "Dragging did not order the troops.");
			choose(pane, IDC_ARMY_TROOPS_LIST, 1);
			press(pane, IDC_NEW_EDIT_BUTTON);
			check(quantity(pane.troops, 1) == 5, "No creatures were added.");
			pane.control(IDC_ARMY_TROOPS_LIST).focus();
			owner.pressKey({ Key::Delete, 0 });
			check(!pane.troops.get_stack(1), "The Delete key left the stack.");
			pane.enable(false);
			check(pane.troops.is_empty(), "A disabled panel has troops.");
			pane.enable(true);
			check(pane.troops == troops, "The enabled panel does not begin anew.");
			owner.close(IDOK);
		});
		// Only creatures are allowed here, so no menu asks for a hero.
		session.player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_CREATURE_STACK_PROPERTIES, "No dialog for creatures.");
			press(dialog, IDC_CREATURE_CUSTOM_QUANTITY);
			type(dialog, IDC_CREATURE_QUANTITY, "5");
			press(dialog, IDOK);
		});
		owner.run();
	}

	// The panels for scripts stand in a page of an event and in one of a quest.
	void place_scripts()
	{
		editor_test::t_session session;
		editor::t_document document(std::make_unique<t_editor_single_scenario_campaign>(k_small_map_size, 1));
		editor::t_edit_context context(document);
		t_editor_script_sequence script;
		t_editor_script_simple_boolean_expression<k_script_boolean_true> condition;
		auto action = editor::action_pane(script, k_script_context_global, context);
		auto question = editor::condition_pane(condition, k_script_context_seers_hut, context);
		Dialog event(IDD_EVENT_SCRIPT);
		Dialog quest(IDD_QUEST_SITE_CONDITION);

		editor::place_panel(event, IDC_PANE, *action);
		editor::place_panel(quest, IDC_PANE, *question);
		check(action->apply() && action->value()->equals(script), "A panel changed the script by itself.");
		check(question->apply() && question->value()->equals(condition), "A panel changed the condition by itself.");
	}

	// The dialogs that are one page or one message, on installed maps.
	void open_small_dialogs()
	{
		editor_test::t_session session;
		auto& window = session.window;
		i32 id = editor_test::open_with<t_editor_sign>(window);

		session.player.then([](Dialog& dialog) {
			check(dialog.id() == IDD_SIGN_PROPERTIES && dialog.text().find('%') == std::string::npos, "The sign's title has a placeholder.");
			type(dialog, IDC_MESSAGE, "Beware.");
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES), "The sign's dialog did not open.");
		check(editor_test::object_of<t_editor_sign>(*editor_test::reread(*window.current()), id).get_text() == "Beware.",
		      "The sign lost its text.");
		check(window.command(ID_EDIT_UNDO) && !window.hasChanges(), "Undo left the sign changed.");

		// Neither the installed maps nor the palettes have an outpost. A windmill has the same panel for its owner.
		id = editor_test::place_new<t_editor_windmill>(session);
		session.player.then([](Dialog& dialog) {
			auto& pane = editor_test::tab(dialog, IDD_OWNABLE_SCRIPTABLE_GENERAL).get<Dialog>(IDD_OWNABLE_OWNER);

			check(dialog.text() == "Windmill Properties", "The windmill's sheet has the title " + dialog.text());
			check(captionOf(pane.control(IDC_OWNER_BLUE).text()).text == get_editor_player_name(k_player_blue), "Wrong name of a player.");
			check(mnemonicOf(pane.control(IDC_OWNER_BLUE).text()) == 'B', "The blue player has no letter for the Alt key.");
			press(pane, IDC_OWNER_BLUE);
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES), "The windmill's dialog did not open.");
		check(editor_test::object_of<t_editor_windmill>(*editor_test::reread(*window.current()), id).get_owner() == k_player_blue,
		      "The windmill lost its owner.");
		check(window.command(ID_EDIT_UNDO) && editor_test::object_of<t_editor_windmill>(*window.current(), id).get_owner() == k_player_gray,
		      "The windmill's owner could not be undone.");

		editor_test::open_with<t_editor_obelisk>(window);
		session.player.then([](Dialog& message) {
			check(message.text().find('%') == std::string::npos, "The oracle's message has a placeholder.");
			press(message, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES) && !window.current()->modified(), "The oracle's message changed the map.");

		id = editor_test::open_with<t_editor_prison>(window);
		session.player.then([](Dialog& dialog) {
			check(dialog.text() == k_prison_property_title.get(), "The prisoner's sheet has another title.");
			auto& bonuses = editor_test::tab(dialog, IDD_HERO_BONUSES);

			type(bonuses, IDC_DAMAGE_BONUS, "12");
			press(dialog, IDOK);
		});
		check(window.command(ID_EDIT_PROPERTIES), "The prison's dialog did not open.");
		check(editor_test::object_of<t_editor_prison>(*editor_test::reread(*window.current()), id).get_hero()
		              .get_bonus(t_editor_hero::k_bonus_attack) == 12, "The prisoner lost the bonus.");
		check(window.command(ID_EDIT_UNDO) && session.player.isDone(), "The prisoner's bonus could not be undone.");
	}
}

static editor_test::t_test const test("shared", [] {
	ask();
	choose_artifacts();
	order_troops();
	place_scripts();
	open_small_dialogs();
});
