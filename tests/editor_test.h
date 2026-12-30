// The campaign editor's tests: every file of tests/editor is one, with its file's name.
//
//     static editor_test::t_test const test("scripts", [] {
//         editor_test::t_session session;
//         i32 id = editor_test::open_with<t_editor_town>(session.window);
//
//         session.player.then([](dialogs::Dialog& dialog) { ... press(dialog, IDOK); });
//         editor_test::check(session.window.command(ID_EDIT_PROPERTIES), "The town's dialog did not open.");
//         auto again = editor_test::reread(*session.window.current());
//         ...
//     });
//
// ctest runs each as editor_<name> in a program of its own. They run without a window and write nothing into the
// installation: platform::file_to_write names a file of the test's own.
//
// editor_pictures.h has a way to draw all dialogs that they open.
#ifndef EDITOR_TEST_H
#define EDITOR_TEST_H

#include <functional>
#include <memory>
#include <string>

#include "fixed_ints.h"
#include "dialogs/Layout.h"
#include "dialogs/Script.h"
#include "document.h"
#include "editor_layout.h"
#include "editor_pictures.h"
#include "editor_window.h"

namespace editor_test
{
	class t_test
	{
	public:
		t_test(char const* name, void (*run)());
	};

	// Throws std::runtime_error with the description.
	void check(bool ok, std::string const& description);
	// Turns the sheet to this page by its tab, as the player does. It is an error if the page in front refuses to go.
	void turn_to(dialogs::Dialog& dialog, dialogs::Page& page);
	// The name of the test on the command line.
	std::string const& running();
	// Turns the sheet to its page with this number, whose title has to be translated.
	dialogs::Page& tab(dialogs::Dialog& dialog, i32 id);

	// The editor with a scripted player in place of a window.
	struct t_session
	{
		t_session();

		t_filmed_script player;
		dialogs::Desktop desktop;
		editor::t_editor_window window;
	};

	using t_wanted = std::function<bool(t_editor_adv_object const&)>;

	// Opens the first installed map that has such an object, shows its scenario and selects the object. Returns its number.
	i32 open_with(editor::t_editor_window& window, t_wanted const& wanted);
	// For an object that no installed map has: one of the palettes, in the middle of a new map, and selected.
	i32 place_new(t_session& session, t_wanted const& wanted);
	template <class t_object>
	i32 open_with(editor::t_editor_window& window)
	{
		return open_with(window, [](t_editor_adv_object const& object) { return dynamic_cast<t_object const*>(&object) != nullptr; });
	}
	template <class t_object>
	i32 place_new(t_session& session)
	{
		return place_new(session, [](t_editor_adv_object const& object) { return dynamic_cast<t_object const*>(&object) != nullptr; });
	}

	// The campaign as it comes back from a file, with the same scenario shown.
	std::unique_ptr<editor::t_document> reread(editor::t_document const& document);
	// An object of the scenario that a document shows.
	template <class t_object>
	t_object const& object_of(editor::t_document const& document, i32 id)
	{
		return dynamic_cast<t_object const&>(static_cast<t_editor_adventure_map const&>(document.map()).get_editor_object(id));
	}
}

#endif
