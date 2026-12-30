#include "fixed_ints.h"
// A small program in the place of the game, which calls only include/platform as the game does. It draws a picture
// that shows whether the screen is right and writes down what the platform tells it, so that a replay can be
// compared with what it should give. It needs no installed game.
//
//   +--------------------------+   red, green, blue and white corners of 20x20 pixels, a frame one pixel wide,
//   |R            G            |   lines one pixel apart and 32 bars that go from dark to light
//   |  | | || |||  color bars  |
//   |B            W            |
//   +--------------------------+
//
// It ends when Escape is released or the window is closed.
#include "platform/clock.h"
#include "platform/file.h"
#include "platform/keys.h"
#include "platform/random.h"
#include "platform/screen.h"
#include "platform/settings.h"
#include "platform/task.h"
#include "platform/window.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	i32 const k_width = 800;
	i32 const k_height = 600;

	std::vector<uint16_t> g_picture(k_width * k_height);

	void fill(i32 left, i32 top, i32 width, i32 height, uint16_t color)
	{
		for (i32 y = top; y < top + height; ++y)
		{
			for (i32 x = left; x < left + width; ++x)
				g_picture[static_cast<std::size_t>(y * k_width + x)] = color;
		}
	}

	void draw_picture()
	{
		uint16_t const white = 0xffff;

		fill(0, 0, k_width, k_height, white);
		fill(1, 1, k_width - 2, k_height - 2, 0x2104);
		fill(0, 0, 20, 20, platform::k_red_mask);
		fill(k_width - 20, 0, 20, 20, platform::k_green_mask);
		fill(0, k_height - 20, 20, 20, platform::k_blue_mask);
		fill(k_width - 20, k_height - 20, 20, 20, white);
		for (i32 x = 100; x < 300; x += 2)
			fill(x, 100, 1, 200, white);
		for (i32 y = 100; y < 300; y += 2)
			fill(320, y, 200, 1, white);
		for (i32 i = 0; i < 32; ++i)
		{
			fill(80 + i * 20, 340, 20, 40, static_cast<uint16_t>(i << 11));
			fill(80 + i * 20, 380, 20, 40, static_cast<uint16_t>(i << 6));
			fill(80 + i * 20, 420, 20, 40, static_cast<uint16_t>(i));
			fill(80 + i * 20, 460, 20, 40, static_cast<uint16_t>(i << 11 | i << 6 | i));
		}
		platform::copy_to_screen(0, 0, k_width, k_height, g_picture.data(), k_width * 2);
	}

	// A square where the mouse was pressed, copied alone.
	void mark(i32 x, i32 y, uint16_t color)
	{
		i32 const left = x < 4 ? 0 : x > k_width - 5 ? k_width - 9 : x - 4;
		i32 const top = y < 4 ? 0 : y > k_height - 5 ? k_height - 9 : y - 4;

		fill(left, top, 9, 9, color);
		platform::copy_to_screen(left, top, 9, 9, &g_picture[static_cast<std::size_t>(top * k_width + left)], k_width * 2);
	}

	char const* const k_kinds[] = {
		"mouse-move", "left-down", "left-up", "left-double", "right-down", "right-up", "right-double",
		"key-down", "key-up", "character", "activate", "deactivate", "close",
	};

	// A task as the game's sound thread is one: it counts four times a second until it is told to stop.
	platform::t_task_lock*   g_lock;
	platform::t_task_signal* g_wake;
	i32                      g_beats = 0;
	bool                     g_stop = false;

	uint32_t beat(void*)
	{
		while (!g_stop)
		{
			platform::lock(g_lock);
			++g_beats;
			platform::unlock(g_lock);
			platform::wait_for_signal(g_wake, 250);
		}
		return 0;
	}

	void try_files_and_settings()
	{
		char const* key = "SOFTWARE\\New World Computing\\Heroes of Might and Magic IV";
		i32         number = 0;
		std::string text;

		platform::write_setting(platform::k_settings_user, key, "resolution", 1024);
		platform::write_setting(platform::k_settings_user, key, "last \"map\"", "maps\\Tutorial.h4c");
		std::printf("setting %d %d %s\n", platform::read_setting(platform::k_settings_user, key, "Resolution", number),
              number, platform::read_setting(platform::k_settings_user, key, "last \"map\"", text) ? text.c_str() : "?");

		FILE* file = platform::open_file("Games\\Test.h4s", "wb");

		std::fputs("saved", file);
		std::fclose(file);
		std::printf("folder %s, change %d", platform::current_folder().c_str(), platform::change_folder("GAMES"));
		std::printf(" %s\n", platform::current_folder().c_str());

		platform::t_found_file   found;
		platform::t_file_search* search = platform::find_first("*.*", found);

		do
			std::printf("found %s%s %u\n", found.name, found.is_folder ? "/" : "", found.is_folder ? 0 : found.size);
		while (platform::find_next(search, found));
		platform::close_find(search);
		platform::change_folder("..");
		std::printf("deleted %d %d\n", platform::delete_file("games/test.H4S"), platform::delete_file("games/test.h4s"));
	}
}

i32 game_main(char const* command_line)
{
	uint32_t const start = platform::milliseconds();

	std::printf("arguments [%s], time of day %jd, random %d\n", command_line,
             static_cast<intmax_t>(platform::current_time()), platform::msvc_rand());
	try_files_and_settings();
	platform::open_window("Heroes IV: the platform's window");
	platform::open_screen(k_width, k_height, std::strstr(command_line, "full") != nullptr);
	draw_picture();
	g_lock = platform::create_lock();
	g_wake = platform::create_signal();

	platform::t_task* task = platform::start_task(beat, nullptr);

	for (;;)
	{
		platform::t_event event;

		if (!platform::next_event(event))
		{
			platform::wait_for_event(1000);
			continue;
		}

		i32 x;
		i32 y;

		platform::get_mouse_position(x, y);
		platform::lock(g_lock);
		std::printf("%6u %-12s key %3d at %3d,%3d buttons %d%d%d ctrl %d shift %d; mouse %3d,%3d; beats %d\n",
              platform::milliseconds() - start, k_kinds[event.kind], event.key, event.x, event.y, event.left_button,
              event.right_button, event.middle_button, event.control_key, event.shift_key, x, y, g_beats);
		platform::unlock(g_lock);
		if (event.kind == platform::k_event_left_button_down || event.kind == platform::k_event_left_double_click)
			mark(event.x, event.y, event.kind == platform::k_event_left_double_click ? 0xffe0 : 0xf81f);
		if (event.kind == platform::k_event_close || (event.kind == platform::k_event_key_up && event.key == VK_ESCAPE))
			break;
	}
	g_stop = true;
	platform::set_signal(g_wake);
	platform::wait_for_task(task);
	platform::close_task(task);
	platform::close_signal(g_wake);
	platform::close_lock(g_lock);
	std::printf("the end at %u, Shift is %s\n", platform::milliseconds() - start,
             platform::is_key_down(VK_SHIFT) ? "down" : "up");
	return 0;
}
