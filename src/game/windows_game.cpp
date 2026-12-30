#include "precompiled.h"

#include "windows_game.h"

#include "adventure_sounds.h"
#include "configuration.h"
#include "convert_16_bit.h"
#include "debug_message.h"
#include "direct_paint_surface.h"
#include "direct_surface_16.h"
#include "elements_of.h"
#include "main_window.h"
#include "menu_commands.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "screen_resolution.h"
#include "shared_ptr.h"
#include "window.h"

#include <stdlib.h>
#include <string.h>

#include "platform/file.h"
#include "platform/keys.h"
#include "platform/notice.h"
#include "platform/screen.h"
#include "platform/window.h"

// Windows are painted in pieces of this size.
i32 const k_paint_buffer_width = 400;
i32 const k_paint_buffer_height = 300;

struct t_key_code_pair
{
	i32        windows_key;
	t_key_code code;
};

static t_windows_game* g_windows_game = NULL;

static bool g_mouse_is_captured = false;

// What the windows are painted on. What changed in it is copied to the screen of the platform, which the player
// sees: on Windows that was the primary surface of Direct Draw.
static t_owned_ptr<t_memory_bitmap<u16> > g_back_buffer;

static bool g_full_screen = false;

static bool g_changing_resolutions = false;

static bool g_drag_may_begin = false; // the left button went down and the mouse has not moved since

static t_screen_point g_current_resolution;

// The desktop that the game is told of is always the same and large enough for a window of each of the game's
// sizes. So the game never chooses by the monitor of the computer it happens to run on.
static t_screen_point g_desktop_size(1600, 1200);

static bool g_is_inactive = true;

t_graphics_mode g_game_graphics_modes[k_game_graphics_mode_count] = {
	{ k_low_resolution_width, k_low_resolution_height, false },
	{ k_medium_resolution_width, k_medium_resolution_height, false },
	{ k_high_resolution_width, k_high_resolution_height, false }
};

static t_key_code_pair k_key_codes[] = {
	{ VK_BACK, k_key_backspace },
	{ VK_TAB, k_key_tab },
	{ VK_RETURN, k_key_enter },
	{ VK_ESCAPE, k_key_escape },
	{ VK_PRIOR, k_key_page_up },
	{ VK_NEXT, k_key_page_down },
	{ VK_END, k_key_end },
	{ VK_HOME, k_key_home },
	{ VK_LEFT, k_key_left },
	{ VK_UP, k_key_up },
	{ VK_RIGHT, k_key_right },
	{ VK_DOWN, k_key_down },
	{ VK_INSERT, k_key_insert },
	{ VK_DELETE, k_key_delete },
	{ VK_NUMPAD0, k_keypad_0 },
	{ VK_NUMPAD1, k_keypad_1 },
	{ VK_NUMPAD2, k_keypad_2 },
	{ VK_NUMPAD3, k_keypad_3 },
	{ VK_NUMPAD4, k_keypad_4 },
	{ VK_NUMPAD5, k_keypad_5 },
	{ VK_NUMPAD6, k_keypad_6 },
	{ VK_NUMPAD7, k_keypad_7 },
	{ VK_NUMPAD8, k_keypad_8 },
	{ VK_NUMPAD9, k_keypad_9 },
	{ VK_MULTIPLY, k_keypad_multiply },
	{ VK_ADD, k_keypad_add },
	{ VK_SUBTRACT, k_keypad_subtract },
	{ VK_DECIMAL, k_keypad_decimal },
	{ VK_DIVIDE, k_keypad_divide },
	{ VK_F1, k_key_f1 },
	{ VK_F2, k_key_f2 },
	{ VK_F3, k_key_f3 },
	{ VK_F4, k_key_f4 },
	{ VK_F5, k_key_f5 },
	{ VK_F6, k_key_f6 },
	{ VK_F7, k_key_f7 },
	{ VK_F8, k_key_f8 },
	{ VK_F9, k_key_f9 },
	{ VK_F10, k_key_f10 },
	{ VK_F11, k_key_f11 },
	{ VK_F12, k_key_f12 }
};

// The version that the resources of heroes4.exe name.
static std::string g_product_version = "3.0WoW";

bool g_game_keys[k_game_key_count];

namespace
{
	t_mouse_event_handler g_left_button_down_handler;

	t_mouse_event_handler g_left_button_up_handler;

	t_mouse_event_handler g_left_button_double_clicked_handler;

	t_mouse_event_handler g_right_button_down_handler;

	t_mouse_event_handler g_right_button_up_handler;

	t_mouse_event_handler g_right_button_double_clicked_handler;

	t_key_pressed_handler g_key_pressed_handler;

	t_char_pressed_handler g_char_pressed_handler;
}

void set_left_button_down_handler(t_mouse_event_handler handler)
{
	g_left_button_down_handler = handler;
}

void set_left_button_up_handler(t_mouse_event_handler handler)
{
	g_left_button_up_handler = handler;
}

void set_left_button_double_clicked_handler(t_mouse_event_handler handler)
{
	g_left_button_double_clicked_handler = handler;
}

void set_right_button_down_handler(t_mouse_event_handler handler)
{
	g_right_button_down_handler = handler;
}

void set_right_button_up_handler(t_mouse_event_handler handler)
{
	g_right_button_up_handler = handler;
}

void set_right_button_double_clicked_handler(t_mouse_event_handler handler)
{
	g_right_button_double_clicked_handler = handler;
}

void set_key_pressed_handler(t_key_pressed_handler handler)
{
	g_key_pressed_handler = handler;
}

void set_char_pressed_handler(t_char_pressed_handler handler)
{
	g_char_pressed_handler = handler;
}

void set_left_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                              t_mouse_event_handler const& double_clicked)
{
	g_left_button_down_handler = down;
	g_left_button_up_handler = up;
	g_left_button_double_clicked_handler = double_clicked;
}

void set_right_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                               t_mouse_event_handler const& double_clicked)
{
	g_right_button_down_handler = down;
	g_right_button_up_handler = up;
	g_right_button_double_clicked_handler = double_clicked;
}

void get_left_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked)
{
	down = g_left_button_down_handler;
	up = g_left_button_up_handler;
	double_clicked = g_left_button_double_clicked_handler;
}

void get_right_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked)
{
	down = g_right_button_down_handler;
	up = g_right_button_up_handler;
	double_clicked = g_right_button_double_clicked_handler;
}

t_key_pressed_handler get_key_pressed_handler()
{
	return g_key_pressed_handler;
}

t_char_pressed_handler get_char_pressed_handler()
{
	return g_char_pressed_handler;
}

// What the windows are painted on: the back buffer if there is one.
static t_abstract_bitmap<u16>* g_paint_surface;

static t_screen_point g_paint_offset; // the point of the screen that the upper left corner of the surface shows

void paint_windows()
{
	if (!t_window::painting_needed())
		return;
	g_paint_surface = g_back_buffer.get();
	g_paint_offset = t_window::get_main_window()->get_screen_rect().top_left();

	t_screen_rect rect(0, 0, 0, 0);

	t_window::paint_windows(rect);
	if (rect.width() != 0)
	{
		t_screen_rect source = rect - g_paint_offset;

		platform::copy_to_screen(rect.left, rect.top, rect.width(), rect.height(),
                           g_back_buffer->advance_line(g_back_buffer->get_data_ptr(), source.top) + source.left,
                           g_back_buffer->get_pitch());
	}
}

t_direction get_key_direction()
{
	if ((g_game_keys[k_game_key_up] && g_game_keys[k_game_key_right]) || g_game_keys[k_game_key_up_right])
		return k_direction_northeast;
	if ((g_game_keys[k_game_key_up] && g_game_keys[k_game_key_left]) || g_game_keys[k_game_key_up_left])
		return k_direction_northwest;
	if ((g_game_keys[k_game_key_down] && g_game_keys[k_game_key_right]) || g_game_keys[k_game_key_down_right])
		return k_direction_southeast;
	if ((g_game_keys[k_game_key_down] && g_game_keys[k_game_key_left]) || g_game_keys[k_game_key_down_left])
		return k_direction_southwest;
	if (g_game_keys[k_game_key_up])
		return k_direction_north;
	if (g_game_keys[k_game_key_down])
		return k_direction_south;
	if (g_game_keys[k_game_key_left])
		return k_direction_west;
	if (g_game_keys[k_game_key_right])
		return k_direction_east;
	return k_direction_count;
}

static void window_handler(platform::t_event const& input);

// Returns false if there is no message.
static bool process_one_windows_message()
{
	platform::t_event event;

	if (platform::next_event(event))
	{
		window_handler(event);
		return true;
	}
	return false;
}

extern bool g_ignore_input;

void clear_pending_messages()
{
	g_ignore_input = true;
	while (process_one_windows_message())
		;
	g_ignore_input = false;
}

t_windows_game::t_windows_game(std::string const& name, i32 icon, i32 menu)
{
	m_name = name;
	m_icon = icon;
	m_menu = menu;
	g_windows_game = this;
}

// The window of the port has no menu bar. Its File menu repeats buttons of the game. Its Cheat menu, which the
// original shows when the command line asks for it, is not there yet.
void t_windows_game::load_menu(i32 id)
{
	if (id == k_menu_with_cheats)
		platform::report("cheat menu", "the window has no menu bar");
}

void check_menu_item(i32 id, bool checked)
{
}

void enable_menu_item(i32 id, bool enabled)
{
}

void load_cheat_menu()
{
	if (g_windows_game != NULL)
		g_windows_game->load_menu(k_menu_with_cheats);
}

void load_menu_without_cheats()
{
	if (g_windows_game != NULL)
		g_windows_game->load_menu(k_menu_without_cheats);
}

// The original destroys its window here, and the window ends the game when it goes.
void close_game()
{
	t_game_application::exit(0);
}

void process_message()
{
	bool processed = process_one_windows_message();

	paint_windows();

	u32 time = g_windows_game->idle();

	if (!processed)
		platform::wait_for_event(time);
}

t_screen_point get_mouse_screen_position()
{
	t_screen_point point;

	platform::get_mouse_position(point.x, point.y);
	return point;
}

t_screen_point get_mouse_position(t_window const* window)
{
	t_screen_point point;

	platform::get_mouse_position(point.x, point.y);
	if (window == NULL)
		window = t_window::get_main_window();
	return window->to_client(point);
}

t_screen_point get_desktop_size()
{
	return g_desktop_size;
}

// Fills the event and returns the window that the mouse is on.
static t_window* create_mouse_event(platform::t_event const& input, t_mouse_event& event)
{
	event.screen_point.x = input.x;
	event.screen_point.y = input.y;
	event.control_key = input.control_key;
	event.left_button = input.left_button;
	event.middle_button = input.middle_button;
	event.right_button = input.right_button;
	event.shift_key = input.shift_key;

	t_window* window = t_window::get_mouse_window(event.screen_point);

	if (window != NULL)
		event.point = window->to_client(event.screen_point);
	return window;
}

// The original keeps the mouse for itself while it is over the window. The platform tells of the mouse only
// inside the screen, so it is over the window from its first move on.
static void mouse_move(platform::t_event const& input)
{
	t_mouse_event event;

	t_game_application::close_help_balloon();

	t_window* window = create_mouse_event(input, event);

		if (!g_mouse_is_captured)
		{
			g_mouse_is_captured = true;
			t_game_application::update_cursor();
	}
	g_windows_game->mouse_move(window, event);
	if (g_drag_may_begin && window != NULL)
		window->drag_event(event);
	g_drag_may_begin = false;
}

static void left_button_down(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_left_button_down_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->left_button_down(event);
	g_drag_may_begin = true;
}

static void left_button_up(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);

	g_drag_may_begin = false;
	t_game_application::close_help_balloon();

	bool handled = false;

	g_left_button_up_handler(&event, &handled);
	if (handled)
		return;
	if (window == NULL)
		t_window::cancel_drag();
	else
	{
		window->accept_drag(event);
		window->left_button_up(event);
	}
}

static void left_double_click(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);
	bool                    handled = false;

	g_left_button_double_clicked_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->left_double_click(event);
}

static void right_button_down(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_right_button_down_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->right_button_down(event);
}

static void right_button_up(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_right_button_up_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->right_button_up(event);
}

static void right_double_click(platform::t_event const& input)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(input, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_right_button_double_clicked_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->right_double_click(event);
}

static void create_back_buffer()
{
	g_back_buffer.reset(new t_memory_bitmap<u16>(g_current_resolution.x, g_current_resolution.y));
}

i32 const k_windows_key_count = 256;
// The keys that count as characters, from the blank on.
i32 const k_first_character_key = ' ';
i32 const k_last_character_key = 127;

// Retail bug: the codes from 32 to 127 are taken for those of characters before the table is
// asked. So on the number pad minus counts as the point, the point as the slash, and the slash as
// a key that does not exist.
static t_key_code translate_key_code(i32 windows_key)
{
	static t_key_code key_codes[k_windows_key_count];
	static bool is_initialized = false;
	i32         i;

	if (windows_key < 0 || windows_key >= k_windows_key_count)
		return k_key_none;
	if (windows_key >= k_first_character_key && windows_key <= k_last_character_key)
		return static_cast<t_key_code>(windows_key);
	if (!is_initialized)
	{
		for (i = 0; i < k_windows_key_count; i++)
			key_codes[i] = k_key_none;
		for (i = 0; i < ELEMENTS_OF(k_key_codes); i++)
			key_codes[k_key_codes[i].windows_key] = k_key_codes[i].code;
		is_initialized = true;
	}
	return key_codes[windows_key];
}

bool g_ignore_input = false; // while the pending messages are cleared

static void get_game_keys()
{
	memset(g_game_keys, 0, sizeof(g_game_keys));
	g_game_keys[k_game_key_up] = platform::is_key_down(VK_UP) || platform::is_key_down(VK_NUMPAD8);
	g_game_keys[k_game_key_down] = platform::is_key_down(VK_DOWN) || platform::is_key_down(VK_NUMPAD2);
	g_game_keys[k_game_key_left] = platform::is_key_down(VK_LEFT) || platform::is_key_down(VK_NUMPAD4);
	g_game_keys[k_game_key_right] = platform::is_key_down(VK_RIGHT) || platform::is_key_down(VK_NUMPAD6);
	g_game_keys[k_game_key_down_left] = platform::is_key_down(VK_NUMPAD1);
	g_game_keys[k_game_key_down_right] = platform::is_key_down(VK_NUMPAD3);
	g_game_keys[k_game_key_up_left] = platform::is_key_down(VK_NUMPAD7);
	g_game_keys[k_game_key_up_right] = platform::is_key_down(VK_NUMPAD9);
	g_game_keys[k_game_key_page_up] = platform::is_key_down(VK_PRIOR);
	g_game_keys[k_game_key_page_down] = platform::is_key_down(VK_NEXT);
}

static void window_handler(platform::t_event const& input)
{
	bool handled = false;

	switch (input.kind)
	{
		case platform::k_event_character:
			if (g_ignore_input)
				break;
			{
				char character = input.key;

				g_char_pressed_handler(&character, &handled);
			}
			if (handled)
				return;
			if (t_window::get_keyboard_focus() != NULL)
				t_window::get_keyboard_focus()->key_press(input.key);
			return;

		case platform::k_event_close:
				t_game_application::exit(EXIT_SUCCESS);
			return;

		case platform::k_event_key_down:
			if (g_ignore_input)
				break;
			{
				t_key_code code = translate_key_code(input.key);

				g_key_pressed_handler(&code, &handled);
				if (handled)
					break;
				if (code != k_key_none && t_window::get_keyboard_focus() != NULL)
				{
					t_game_application::close_help_balloon();
					get_game_keys();

					t_key_event event(code, build_extended_key_flags());

					t_window::get_keyboard_focus()->key_down(event);
				}
			}
			break;

		// Retail bug: the break is missing, so each released key also counts as a double click of
		// the left button. The place that the flags of the key give lies below the screen: only a
		// window that holds the mouse, and t_override_input, get it.
		//
		// Windows gives the message of a key its number where one of the mouse has the buttons that
		// are held, and the count of its repeats and its place on the keyboard where that has the
		// position. So the click is at x 1, with the buttons and keys that the bits of the number
		// stand for. Its y is 49152 here; the original adds the key's place on the keyboard, 1 to 339.
		case platform::k_event_key_up:
		{
			t_key_code code = translate_key_code(input.key);

			if (code != k_key_none)
			{
				get_game_keys();

				t_key_event event(code, build_extended_key_flags());

				t_window::get_modal_window()->key_up(event);
			}

			platform::t_event click = input;

			click.x = 1;
			click.y = 0xc000;
			click.left_button = (input.key & 0x01) != 0;
			click.right_button = (input.key & 0x02) != 0;
			click.shift_key = (input.key & 0x04) != 0;
			click.control_key = (input.key & 0x08) != 0;
			click.middle_button = (input.key & 0x10) != 0;
			if (g_ignore_input)
				break;
			left_double_click(click);
			return;
		}

		case platform::k_event_left_double_click:
			if (g_ignore_input)
				break;
			left_double_click(input);
			return;

		case platform::k_event_left_button_down:
			if (g_ignore_input)
				break;
			left_button_down(input);
			return;

		case platform::k_event_left_button_up:
			if (g_ignore_input)
				break;
			left_button_up(input);
			return;

		case platform::k_event_mouse_move:
			mouse_move(input);
			return;

		case platform::k_event_right_double_click:
			if (g_ignore_input)
				break;
			right_double_click(input);
			return;

		case platform::k_event_right_button_down:
			if (g_ignore_input)
				break;
			right_button_down(input);
			return;

		case platform::k_event_right_button_up:
			if (g_ignore_input)
				break;
			right_button_up(input);
			return;

		// The original also makes its surfaces again here, which Windows takes from a program that is not in front.
		case platform::k_event_activate:
				g_is_inactive = false;
				handle_adventure_sound_minimization(false);
			break;

		case platform::k_event_deactivate:
			g_is_inactive = true;
			handle_adventure_sound_minimization(true);
			break;
	}
}

void t_windows_game::create_window()
{
	platform::open_window(get_main_window_caption().c_str());
}
static t_owned_ptr<t_direct_surface_16> g_direct_paint_buffer;

i32 game_main(char const* command_line)
{
	if (g_windows_game == 0)
		return EXIT_SUCCESS;
	g_windows_game->create_arguments_map(command_line);
	g_windows_game->create_window();
#ifdef _DEBUG
	{
		t_game_application::t_argument_map const&          arguments = t_game_application::get().get_command_line_arguments_map();
		t_game_application::t_argument_map::const_iterator argument;

		for (argument = arguments.begin(); argument != arguments.end(); ++argument)
		{
			if (argument->second.size() > 0)
				DEBUG_MESSAGE(format_string("%s = %s\n", argument->first.c_str(), argument->second.c_str()).c_str());
			else
				DEBUG_MESSAGE(format_string("%s\n", argument->first.c_str()).c_str());
		}
	}
#endif
	// The screen of the platform has each of the game's sizes, and its pixels are always the same.
	set_pixel_masks(platform::k_red_mask, platform::k_green_mask, platform::k_blue_mask);
	for (i32 i = 0; i < k_game_graphics_mode_count; i++)
		g_game_graphics_modes[i].is_available = true;
	g_direct_paint_buffer.reset(new t_direct_surface_16(k_paint_buffer_width, k_paint_buffer_height));
	g_windows_game->run();
	return EXIT_SUCCESS;
}
t_screen_rect get_main_window_rect()
{
	return t_screen_rect(0, 0, g_current_resolution.x, g_current_resolution.y);
}

// Nothing covers a part of the window.
void get_main_window_visible_rects(std::vector<t_screen_rect>& rects)
{
	t_window* main_window = t_window::get_main_window();

		rects.push_back(main_window->get_screen_rect());
}

// Paints the window piece by piece, as large as the buffer of the surface.
static void paint_window(t_window* window, t_paint_surface& surface, t_screen_rect const& rect)
{
	t_screen_point point;
	t_screen_point size = surface.get_screen_rect().size();

	for (point.x = rect.left; point.x < rect.right; point.x += size.x)
	{
		for (point.y = rect.top; point.y < rect.bottom; point.y += size.y)
		{
			t_screen_rect piece(point.x, point.y, point.x + size.x, point.y + size.y);

			piece = intersection(piece, rect);
			surface.set_screen_rect(piece);
			window->paint(surface);
			surface.copy_buffer();
		}
	}
}

void paint_window(t_window* window, t_screen_point origin, t_screen_rect const& rect)
{
	if (rect.width() <= 0 || rect.height() <= 0)
		return;

		i32                    width = g_direct_paint_buffer->get_width();
		i32                    height = g_direct_paint_buffer->get_height();
		t_direct_paint_surface surface(g_paint_offset, g_paint_surface, g_direct_paint_buffer->get_surface(), origin,
                                 t_screen_rect(0, 0, width, height));

		paint_window(window, surface, rect);
}

static void paint_transparency(t_window* window, t_paint_surface& surface, t_window_rect& rect)
{
	t_screen_point point;
	t_screen_point size = surface.get_screen_rect().size();
	t_screen_point origin = surface.get_window_origin();

	for (point.x = rect.left; point.x < rect.right; point.x += size.x)
	{
		for (point.y = rect.top; point.y < rect.bottom; point.y += size.y)
		{
			t_screen_rect piece(point.x, point.y, point.x + size.x, point.y + size.y);

			piece = intersection(piece, rect);
			surface.set_screen_rect(piece);
			surface.set_window_origin(origin);
			window->paint_transparency(surface, rect.windows);
		}
	}
}

void paint_window_transparency(t_window* window, t_screen_point origin, t_window_rect& rect)
{
	if (rect.width() <= 0 || rect.height() <= 0)
		return;

		i32                             width = g_direct_paint_buffer->get_width();
		i32                             height = g_direct_paint_buffer->get_height();
	t_buffered_direct_paint_surface surface(g_paint_offset, g_paint_surface, g_direct_paint_buffer->get_surface(), origin,
                                         t_screen_rect(0, 0, width, height));

		paint_transparency(window, surface, rect);
}

bool in_full_screen_mode()
{
	return g_full_screen;
}

// Never called.
bool changing_resolutions()
{
	return g_changing_resolutions;
}

void toggle_fullscreen()
{
	set_config_value("full_screen", !g_full_screen);
	set_resolution(g_current_resolution.x, g_current_resolution.y, true, !g_full_screen);
}

// A window may only be shown on a desktop that is large enough.
void set_resolution(i32 width, i32 height, bool repaint, bool full_screen)
{
	if (width == g_current_resolution.x && height == g_current_resolution.y && full_screen == g_full_screen)
		return;

	t_window* main_window = t_window::get_main_window();

	g_changing_resolutions = true;
	g_current_resolution.x = width;
	g_current_resolution.y = height;
	if (width + 10 > g_desktop_size.x || height + 60 > g_desktop_size.y)
		full_screen = true;
	main_window->set_visible(false);
		g_full_screen = full_screen;
	platform::open_screen(width, height, full_screen);
	create_back_buffer();
	main_window->set_visible(true);
	g_changing_resolutions = false;
	// Windows tells the window of its new size and has it painted again.
	main_window->move(t_screen_rect(0, 0, width, height));
	t_window::invalidate_main_window(t_screen_rect(0, 0, width, height));
}

void fatal_error(std::string const& message)
{
	platform::show_notice(message.c_str(), "Fatal Error");
	exit(EXIT_SUCCESS);
}

std::string get_current_folder()
{
	return platform::current_folder();
}

bool is_game_inactive()
{
	return g_is_inactive;
}

bool run_program(std::string const& command_line)
{
	return platform::run_program(command_line.c_str());
}

std::string get_product_version()
{
	return g_product_version;
}

// Makes the file if there is none.
void create_empty_file(std::string const& name)
{
	FILE* file = platform::open_file(name.c_str(), "rb");

	if (file == 0)
		file = platform::open_file(name.c_str(), "wb");
	if (file != 0)
		fclose(file);
}
