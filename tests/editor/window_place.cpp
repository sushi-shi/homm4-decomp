// The place, the size and the state of the window from one run to the next.
#include "precompiled.h"

#include "editor_test.h"

#include <fstream>
#include <optional>

#include "dialogs/WindowPainter.h"
#include "platform/file.h"
#include "settings.h"

namespace
{
	using namespace dialogs;
	using editor_test::check;

	char const k_file[] = "campaign_editor.settings";

	// A window on a screen that is not there: the player has left it like this.
	class t_left_window : public WindowPainter
	{
	public:
		explicit t_left_window(WindowSize const& size) : m_size(size) {}

		std::vector<Action> paint(Desktop&, bool) override { return {}; }
		i32 textWidth(std::string const& text) override { return m_script.textWidth(text); }
		WindowSize size() const override { return m_size; }
		void setIcon(std::vector<Image> const&) override {}
		bool savePicture(std::string const&, Dialog const*) override { return false; }
		Rect placeOf(Control const&) const override { return {}; }

	private:
		WindowSize m_size;
		Script m_script;
	};

	void close_editor(WindowSize const& size)
	{
		t_left_window painter(size);
		Desktop desktop(painter, editor::layout);
		editor::t_editor_window window;

		check(window.onClose(), "The editor did not close.");
	}

	// What the next start reads.
	WindowSize next_start()
	{
		editor::get_settings() = {};
		editor::read_settings();
		return editor::get_settings().window;
	}

	void check_size(WindowSize const& found, WindowSize const& wanted, std::string const& where)
	{
		check(found.width == wanted.width && found.height == wanted.height, "Another size " + where + ".");
		check(found.place.has_value() == wanted.place.has_value()
        && (!found.place || (found.place->x == wanted.place->x && found.place->y == wanted.place->y)),
        "Another place " + where + ".");
	}

	void write_file(std::string const& text)
	{
		std::ofstream(platform::file_to_write(k_file)) << text;
	}
}

static editor_test::t_test const test("window_place", [] {
	platform::delete_file(k_file);
	platform::delete_file("Data/current.aop");

	WindowSize const first = next_start();

	check(first.width == 1240 && first.height == 820 && !first.place && !first.maximized, "The first window has another size.");

	// The second screen can lie to the left of the first and above it.
	WindowSize const windows[] = {
		{ 1300, 900, false, Point{ 37, 64 } },
		{ 1280, 860, true, Point{ -1500, -20 } },
		{ 1290, 840, false, std::nullopt },
	};

	for (auto const& left : windows)
	{
		close_editor(left);
		WindowSize const found = next_start();

		check_size(found, left, "in the settings");
		check(found.maximized == left.maximized, "The settings forgot whether the window was maximized.");

		// The window without a screen cannot be maximized, but it has the size and the place that it goes back to.
		auto painter = openWindow(editor::k_window_title, found, roomForDialogs(editor::layout));

		check_size(painter->size(), left, "in the window");
	}

	// A half of a place is none, and a number that nobody could have written counts as missing.
	write_file("window_width=1300\nwindow_height=5\nwindow_maximized=7\nwindow_x=20\n");
	WindowSize const spoiled = next_start();

	check_size(spoiled, { 1300, first.height }, "after a spoiled file");
	check(!spoiled.maximized, "A spoiled file maximized the window.");
	platform::delete_file(k_file);
	platform::delete_file("Data/current.aop");
});
