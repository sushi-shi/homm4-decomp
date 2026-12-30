#include "precompiled.h"

#define _WIN32_DCOM // for CoInitializeEx

#include "windows_game.h"

#include "adventure_sounds.h"
#include "configuration.h"
#include "convert_16_bit.h"
#include "debug_message.h"
#include "dib_section.h"
#include "direct_paint_surface.h"
#include "direct_surface_16.h"
#include "elements_of.h"
#include "main_window.h"
#include "menu_commands.h"
#include "operating_system_interface.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "screen_resolution.h"
#include "shared_ptr.h"
#include "surface_description.h"
#include "window.h"
#include "window_paint_surface.h"
#include "windows_rect.h"

#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <malloc.h>
#include <objbase.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// Windows are painted in pieces of this size.
int const k_paint_buffer_width = 400;
int const k_paint_buffer_height = 300;

struct t_key_code_pair
{
	int        windows_key;
	t_key_code code;
};

static t_windows_game* g_windows_game = NULL;

static HINSTANCE g_instance = NULL;

static HWND g_main_window = NULL;

static HACCEL g_accelerators = NULL;

static int g_show_command = 0;

static bool g_mouse_is_captured = false;

static IDirectDrawClipper* g_clipper = NULL;

static IDirectDraw7* g_direct_draw = NULL;

static IDirectDrawSurface7* g_primary_surface = NULL;

static IDirectDrawSurface7* g_back_buffer = NULL;

static bool g_paint_directly = false; // the pixels of the screen have 15 or 16 bits

static bool g_full_screen = false;

static bool g_changing_resolutions = false;

static bool g_was_inactive = false; // another program was in front of the full screen

static bool g_desktop_has_changed = false; // the surfaces have to be made again

static bool g_drag_may_begin = false; // the left button went down and the mouse has not moved since

static t_shared_ptr<t_dib_section<unsigned short> > g_paint_buffer;

static t_screen_point g_back_buffer_size;

static t_screen_point g_current_resolution;

static t_screen_point g_desktop_size;

static bool g_is_inactive = true;

static int g_desktop_color_bits = 16;

t_graphics_mode g_game_graphics_modes[k_game_graphics_mode_count] = {
	{ k_low_resolution_width, k_low_resolution_height, false },
	{ k_medium_resolution_width, k_medium_resolution_height, false },
	{ k_high_resolution_width, k_high_resolution_height, false }
};

// Where the resources of the program keep its version.
static char g_unicode_version_name[] = "\\StringFileInfo\\040904B0\\ProductVersion";

static char g_ansi_version_name[] = "\\StringFileInfo\\040904e4\\ProductVersion";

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

static HANDLE g_mutex; // exists while the game runs, so that it cannot be started twice

static std::string g_product_version;

bool g_game_keys[k_game_key_count];

HWND t_operating_system_interface::get_game_windows_handle()
{
	return g_main_window;
}

// Never called.
HINSTANCE t_operating_system_interface::get_game_windows_instance()
{
	return g_instance;
}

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

// Never called.
HWND get_main_window_handle()
{
	return g_main_window;
}

// What the windows are painted on: the back buffer if there is one.
static IDirectDrawSurface7* g_paint_surface;

static t_screen_point g_paint_offset; // the point of the screen that the upper left corner of the surface shows

void paint_windows()
{
	if (!t_window::painting_needed())
		return;

	HRESULT result;

	if (g_back_buffer != NULL)
	{
		if (g_back_buffer->IsLost() != DD_OK)
			result = g_back_buffer->Restore();
		result = g_back_buffer->GetBltStatus(DDGBS_CANBLT);
		if (result == DDERR_SURFACEBUSY || result == DDERR_WASSTILLDRAWING)
			return;
		if (result == DDERR_SURFACELOST)
			result = g_back_buffer->Restore();
	}

	g_paint_surface = g_primary_surface;
	g_paint_offset.x = 0;
	g_paint_offset.y = 0;

	t_screen_rect rect(0, 0, 0, 0);

	if (g_primary_surface->IsLost() != DD_OK)
		result = g_primary_surface->Restore();
	if (g_back_buffer != NULL)
	{
		g_paint_surface = g_back_buffer;
		g_paint_offset = t_window::get_main_window()->get_screen_rect().top_left();
	}
	t_window::paint_windows(rect);
	if (g_back_buffer != NULL && rect.width() != 0)
	{
		RECT destination = to_windows_rect(rect);
		RECT source = to_windows_rect(rect - g_paint_offset);

		result = g_primary_surface->GetBltStatus(DDGBS_CANBLT);
		if (result == DDERR_SURFACELOST)
			result = g_primary_surface->Restore();
		if (g_full_screen)
		{
			result = g_primary_surface->BltFast(destination.left, destination.top, g_back_buffer, &source, DDBLTFAST_NOCOLORKEY);
			if (result == DDERR_WASSTILLDRAWING)
				result = g_primary_surface->BltFast(destination.left, destination.top, g_back_buffer, &source, DDBLTFAST_WAIT);
		}
		else
		{
			result = g_primary_surface->Blt(&destination, g_back_buffer, &source, DDBLT_ASYNC, NULL);
			if (result == DDERR_WASSTILLDRAWING)
				result = g_primary_surface->Blt(&destination, g_back_buffer, &source, DDBLT_WAIT, NULL);
		}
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

// Returns false if there is no message.
static bool process_one_windows_message()
{
	MSG message;

	if (PeekMessage(&message, NULL, 0, 0, PM_REMOVE))
	{
		switch (message.message)
		{
			case WM_LBUTTONDOWN:
			case WM_RBUTTONDOWN:
			case WM_MBUTTONDOWN:
				if (g_main_window != NULL && GetActiveWindow() != g_main_window)
					SetActiveWindow(g_main_window);
				break;
			case WM_QUIT:
				t_game_application::exit(message.wParam);
				break;
		}
		if (!TranslateAccelerator(message.hwnd, g_accelerators, &message))
		{
			TranslateMessage(&message);
			DispatchMessage(&message);
		}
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

t_windows_game::t_windows_game(std::string const& name, int icon, int menu)
{
	m_name = name;
	m_icon = icon;
	m_menu = menu;
	g_windows_game = this;
}

void t_windows_game::load_menu(int id)
{
	HMENU old_menu = GetMenu(g_main_window);
	HMENU menu = LoadMenu(g_instance, MAKEINTRESOURCE(id));

	if (menu != NULL && menu != old_menu)
	{
		SetMenu(g_main_window, menu);
		DestroyMenu(old_menu);
	}
}

void check_menu_item(int id, bool checked)
{
	HMENU menu = GetMenu(g_main_window);

	if (checked)
		CheckMenuItem(menu, id, MF_CHECKED);
	else
		CheckMenuItem(menu, id, MF_UNCHECKED);
}

void enable_menu_item(int id, bool enabled)
{
	HMENU menu = GetMenu(g_main_window);

	if (enabled)
		EnableMenuItem(menu, id, MF_ENABLED);
	else
		EnableMenuItem(menu, id, MF_GRAYED);
}

// Never called: the game draws its cursors itself.
void set_hardware_cursor_visible(bool visible)
{
	static bool is_visible = true;

	if (visible == is_visible)
		return;
	ShowCursor(visible);
	is_visible = visible;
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

void close_game()
{
	DestroyWindow(g_main_window);
	g_main_window = NULL;
}

void initialize_platform()
{
	CoInitializeEx(NULL, COINIT_MULTITHREADED);
	ShowWindow(g_main_window, g_show_command);
	UpdateWindow(g_main_window);
}

void process_message()
{
	bool processed = process_one_windows_message();

	paint_windows();

	unsigned long time = g_windows_game->idle();

	if (!processed)
		DWORD result = MsgWaitForMultipleObjects(0, NULL, FALSE, time, QS_ALLEVENTS); // Never read
}

t_screen_point get_mouse_screen_position()
{
	POINT point;

	GetCursorPos(&point);
	return t_screen_point(point.x, point.y);
}

t_screen_point get_mouse_position(t_window const* window)
{
	POINT point;

	GetCursorPos(&point);
	if (window == NULL)
		window = t_window::get_main_window();
	return window->to_client(t_screen_point(point.x, point.y));
}

t_screen_point get_desktop_size()
{
	return g_desktop_size;
}

static void handle_move(int x, int y)
{
	t_window* main_window = t_window::get_main_window();

	if (main_window == NULL || g_changing_resolutions || g_full_screen)
		return;

	POINT origin;
	RECT  client_rect;

	origin.x = 0;
	origin.y = 0;
	ClientToScreen(g_main_window, &origin);
	GetClientRect(g_main_window, &client_rect);
	DEBUG_MESSAGE(format_string("handle_move: %i, %i, %i, %i, %i, %i\n", origin.x, origin.y, client_rect.left,
	                            client_rect.top, client_rect.right, client_rect.bottom).c_str());
	if (client_rect.left == 0 && client_rect.right == 0 && client_rect.top == 0 && client_rect.bottom == 0)
		return;
	main_window->move(t_screen_rect(origin.x, origin.y, origin.x + client_rect.right, origin.y + client_rect.bottom));
}

// Fills the event and returns the window that the mouse is on.
static t_window* create_mouse_event(HWND window_handle, UINT keys, LPARAM position, t_mouse_event& event)
{
	POINT point;

	point.x = LOWORD(position);
	point.y = HIWORD(position);
	ClientToScreen(window_handle, &point);
	event.screen_point.x = point.x;
	event.screen_point.y = point.y;
	event.control_key = (keys & MK_CONTROL) != 0;
	event.left_button = (keys & MK_LBUTTON) != 0;
	event.middle_button = (keys & MK_MBUTTON) != 0;
	event.right_button = (keys & MK_RBUTTON) != 0;
	event.shift_key = (keys & MK_SHIFT) != 0;

	t_window* window = t_window::get_mouse_window(event.screen_point);

	if (window != NULL)
		event.point = window->to_client(event.screen_point);
	return window;
}

static void mouse_move(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event event;

	t_game_application::close_help_balloon();

	t_window* window = create_mouse_event(window_handle, keys, position, event);
	RECT      window_rect;

	GetWindowRect(window_handle, &window_rect);

	t_screen_rect rect = from_windows_rect(window_rect);
	POINT         point;

	point.x = event.screen_point.x;
	point.y = event.screen_point.y;
	if (is_point_in_rect(event.screen_point, rect) && WindowFromPoint(point) == window_handle)
	{
		if (!g_mouse_is_captured)
		{
			SetCapture(window_handle);
			g_mouse_is_captured = true;
			t_game_application::update_cursor();
		}
	}
	else
	{
		if (g_mouse_is_captured)
		{
			ReleaseCapture();
			g_mouse_is_captured = false;
			t_game_application::update_cursor();
		}
	}
	g_windows_game->mouse_move(window, event);
	if (g_drag_may_begin && window != NULL)
		window->drag_event(event);
	g_drag_may_begin = false;
}

static void left_button_down(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_left_button_down_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->left_button_down(event);
	g_drag_may_begin = true;
}

static void left_button_up(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);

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

static void left_double_click(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);
	bool                    handled = false;

	g_left_button_double_clicked_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->left_double_click(event);
}

static void right_button_down(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_right_button_down_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->right_button_down(event);
}

static void right_button_up(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);

	t_game_application::close_help_balloon();

	bool handled = false;

	g_right_button_up_handler(&event, &handled);
	if (handled)
		return;
	if (window != NULL)
		window->right_button_up(event);
}

static void right_double_click(HWND window_handle, UINT keys, LPARAM position)
{
	t_mouse_event           event;
	t_counted_ptr<t_window> window = create_mouse_event(window_handle, keys, position, event);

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
	t_surface_description description;
	RECT                  rect;
	HRESULT               result;

	if (g_full_screen)
	{
		rect.left = 0;
		rect.top = 0;
		rect.bottom = g_current_resolution.y;
		rect.right = g_current_resolution.x;
	}
	else
	{
		if (GetClientRect(g_main_window, &rect))
			DEBUG_MESSAGE(format_string("create_back_buffer: %i, %i, %i, %i\n", rect.left, rect.top, rect.right,
			                            rect.bottom).c_str());
	}
	set_capabilities(description, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_VIDEOMEMORY);
	set_size(description, rect.right, rect.bottom);
	g_back_buffer_size.x = rect.right;
	g_back_buffer_size.y = rect.bottom;
	result = g_direct_draw->CreateSurface(&description, &g_back_buffer, NULL);
	if (result != DD_OK)
		g_back_buffer = NULL;
}

static void change_frame_size(int width, int height)
{
	if (g_back_buffer == NULL)
		return;
	if (width > g_back_buffer_size.x || height > g_back_buffer_size.y)
	{
		g_back_buffer->Release();
		g_back_buffer = NULL;
		create_back_buffer();
	}
}

static void handle_size(int type, int width, int height)
{
	if (type == SIZE_MINIMIZED)
		return;

	t_window* main_window = t_window::get_main_window();

	if (main_window == NULL || g_changing_resolutions)
		return;
	change_frame_size(width, height);

	POINT origin;

	origin.x = 0;
	origin.y = 0;
	ClientToScreen(g_main_window, &origin);
	main_window->move(t_screen_rect(origin.x, origin.y, origin.x + width, origin.y + height));
}

int const k_windows_key_count = 256;
// The keys that count as characters, from the blank on.
int const k_first_character_key = ' ';
int const k_last_character_key = 127;

// Retail bug: the codes from 32 to 127 are taken for those of characters before the table is
// asked. So on the number pad minus counts as the point, the point as the slash, and the slash as
// a key that does not exist.
static t_key_code translate_key_code(int windows_key)
{
	static t_key_code key_codes[k_windows_key_count];
	static bool is_initialized = false;
	int         i;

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
	g_game_keys[k_game_key_up] = GetKeyState(VK_UP) < 0 || GetKeyState(VK_NUMPAD8) < 0;
	g_game_keys[k_game_key_down] = GetKeyState(VK_DOWN) < 0 || GetKeyState(VK_NUMPAD2) < 0;
	g_game_keys[k_game_key_left] = GetKeyState(VK_LEFT) < 0 || GetKeyState(VK_NUMPAD4) < 0;
	g_game_keys[k_game_key_right] = GetKeyState(VK_RIGHT) < 0 || GetKeyState(VK_NUMPAD6) < 0;
	g_game_keys[k_game_key_down_left] = GetKeyState(VK_NUMPAD1) < 0;
	g_game_keys[k_game_key_down_right] = GetKeyState(VK_NUMPAD3) < 0;
	g_game_keys[k_game_key_up_left] = GetKeyState(VK_NUMPAD7) < 0;
	g_game_keys[k_game_key_up_right] = GetKeyState(VK_NUMPAD9) < 0;
	g_game_keys[k_game_key_page_up] = GetKeyState(VK_PRIOR) < 0;
	g_game_keys[k_game_key_page_down] = GetKeyState(VK_NEXT) < 0;
}

static LRESULT CALLBACK window_handler(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
	bool handled = false;

	switch (message)
	{
		case WM_CHAR:
			if (g_ignore_input)
				break;
			{
				char character = w_param;

				g_char_pressed_handler(&character, &handled);
			}
			if (handled)
				return 0;
			if (t_window::get_keyboard_focus() != NULL)
				t_window::get_keyboard_focus()->key_press(w_param);
			return 0;

		case WM_SYSCOMMAND:
			if (w_param == SC_CLOSE)
			{
				t_game_application::exit(EXIT_SUCCESS);
				PostQuitMessage(EXIT_SUCCESS);
				return 0;
			}
			break;

		case WM_COMMAND:
			if (g_ignore_input)
				break;
			if (t_window::get_modal_window() != NULL)
			{
				if (t_window::get_modal_window()->menu_click(LOWORD(w_param)))
					return 0;
			}
			else if (t_window::get_main_window() != NULL)
			{
				if (t_window::get_main_window()->menu_click(LOWORD(w_param)))
					return 0;
			}
			else if (g_windows_game != NULL && g_windows_game->menu_click(LOWORD(w_param)))
				return 0;
			break;

		case WM_DESTROY:
			t_game_application::exit(EXIT_SUCCESS);
			PostQuitMessage(EXIT_SUCCESS);
			return 0;

		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
			if (g_ignore_input)
				break;
			{
				t_key_code code = translate_key_code(w_param);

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
		case WM_KEYUP:
		case WM_SYSKEYUP:
		{
			t_key_code code = translate_key_code(w_param);

			if (code != k_key_none)
			{
				get_game_keys();

				t_key_event event(code, build_extended_key_flags());

				t_window::get_modal_window()->key_up(event);
			}
		}

		case WM_LBUTTONDBLCLK:
			if (g_ignore_input)
				break;
			left_double_click(window, w_param, l_param);
			return 0;

		case WM_LBUTTONDOWN:
			if (g_ignore_input)
				break;
			left_button_down(window, w_param, l_param);
			return 0;

		case WM_LBUTTONUP:
			if (g_ignore_input)
				break;
			left_button_up(window, w_param, l_param);
			return 0;

		case WM_MOVE:
			if (g_full_screen)
				break;
			handle_move(LOWORD(l_param), HIWORD(l_param));
			return 0;

		case WM_MOUSEMOVE:
			mouse_move(window, w_param, l_param);
			return 0;

		case WM_PAINT:
		{
			PAINTSTRUCT paint;

			HDC context = BeginPaint(window, &paint); // Never read: paint.hdc is the same

			t_screen_rect rect = from_windows_rect(paint.rcPaint);

			EndPaint(window, &paint);
			t_window::invalidate_main_window(rect);
			paint_windows();
			return 0;
		}

		case WM_RBUTTONDBLCLK:
			if (g_ignore_input)
				break;
			right_double_click(window, w_param, l_param);
			return 0;

		case WM_RBUTTONDOWN:
			if (g_ignore_input)
				break;
			right_button_down(window, w_param, l_param);
			return 0;

		case WM_RBUTTONUP:
			if (g_ignore_input)
				break;
			right_button_up(window, w_param, l_param);
			return 0;

		case WM_SIZE:
			handle_size(w_param, LOWORD(l_param), HIWORD(l_param));
			return 0;

		case WM_ACTIVATE:
			if (LOWORD(w_param) == WA_ACTIVE || LOWORD(w_param) == WA_CLICKACTIVE)
			{
				if (g_full_screen)
				{
					set_resolution(g_current_resolution.x, g_current_resolution.y, true, false);
					toggle_fullscreen();
				}
				else
					set_resolution(g_current_resolution.x, g_current_resolution.y, true, false);
				g_is_inactive = false;
				handle_adventure_sound_minimization(false);
			}
			if (LOWORD(w_param) == WA_INACTIVE)
			{
				if (g_full_screen)
				{
					handle_size(SIZE_RESTORED, g_current_resolution.x, g_current_resolution.y);
					g_was_inactive = true;
				}
				g_is_inactive = true;
				handle_adventure_sound_minimization(true);
			}
			break;

		// Retail bug: the new size and colors of the desktop are noted only after
		// set_resolution has looked at the old ones, so a window that is too large for the
		// new desktop stays a window.
		case WM_DISPLAYCHANGE:
			if (!g_full_screen && g_primary_surface != NULL)
			{
				g_desktop_has_changed = true;
				set_resolution(g_current_resolution.x, g_current_resolution.y, true, false);
				g_desktop_has_changed = false;
				t_window::get_main_window()->invalidate();
			}
			if (g_changing_resolutions)
				break;
			g_desktop_size.x = LOWORD(l_param);
			g_desktop_size.y = HIWORD(l_param);
			g_desktop_color_bits = w_param;
			break;
	}
	return DefWindowProc(window, message, w_param, l_param);
}

static ATOM register_window_class(HINSTANCE instance, char const* name, int icon, int menu)
{
	WNDCLASSEX window_class;
	HCURSOR    cursor = static_cast<HCURSOR>(
        LoadImage(instance, MAKEINTRESOURCE(k_game_cursor), IMAGE_CURSOR, 32, 32, LR_CREATEDIBSECTION));

	if (cursor == NULL)
	{
#ifdef _DEBUG
		void* message = NULL;

		FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL,
		              GetLastError(), 0, reinterpret_cast<char*>(&message), 0, NULL);

		std::string text("LoadImage: ");

		text += static_cast<char const*>(message);
		text += "\n";
		LocalFree(message);
		DEBUG_MESSAGE(text.c_str());
#endif
		cursor = LoadCursor(NULL, IDC_ARROW);
	}
	window_class.cbSize = sizeof(window_class);
	window_class.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	window_class.lpfnWndProc = window_handler;
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = instance;
	window_class.hIcon = LoadIcon(instance, MAKEINTRESOURCE(icon));
	window_class.hCursor = cursor;
	window_class.hbrBackground = NULL;
	window_class.lpszMenuName = MAKEINTRESOURCE(menu);
	window_class.lpszClassName = name;
	window_class.hIconSm = NULL;
	return RegisterClassEx(&window_class);
}

void t_windows_game::create_window()
{
	register_window_class(g_instance, m_name.c_str(), m_icon, m_menu);
	g_main_window = CreateWindow(m_name.c_str(), get_main_window_caption().c_str(),
	                             WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT,
	                             k_low_resolution_width, k_low_resolution_height, NULL, NULL, g_instance, NULL);
	g_accelerators = LoadAccelerators(g_instance, reinterpret_cast<char const*>(m_menu));
}

static t_owned_ptr<t_direct_surface_16> g_direct_paint_buffer;

// Returns false if the game runs already.
bool create_mutex()
{
	g_mutex = CreateMutex(NULL, TRUE, "heroes4_execution");
	if (g_mutex == NULL)
		return false;

	DWORD error = GetLastError();

	if (error == ERROR_ALREADY_EXISTS)
	{
		ReleaseMutex(g_mutex);
		g_mutex = NULL;
		return false;
	}
	return true;
}

// Reads the version of the program from its resources.
static void read_product_version()
{
	t_owned_array<char> file_name;
	int                 size = 127;

	do
	{
		size *= 2;
		file_name.reset(new char[size]);
	} while (size <= GetModuleFileName(g_instance, file_name.get(), size));

	DWORD handle;
	DWORD info_size = GetFileVersionInfoSize(file_name.get(), &handle);

	if (info_size == 0)
		return;

	t_owned_array<char> info(new char[info_size]);

	if (!GetFileVersionInfo(file_name.get(), 0, info_size, info.get()))
		return;

	void* text = NULL;
	UINT  length;

	if (!VerQueryValue(info.get(), g_unicode_version_name, &text, &length)
	    && !VerQueryValue(info.get(), g_ansi_version_name, &text, &length))
		return;
	if (text == NULL)
		return;
	g_product_version.assign(static_cast<char*>(text), length);
}

// Notes which of the resolutions of the game exist, and what the pixels look like there.
static HRESULT WINAPI check_display_mode_bits(DDSURFACEDESC2* mode, void* context)
{
	if ((mode->dwWidth != k_low_resolution_width || mode->dwHeight != k_low_resolution_height)
	    && (mode->dwWidth != k_medium_resolution_width || mode->dwHeight != k_medium_resolution_height)
	    && (mode->dwWidth != k_high_resolution_width || mode->dwHeight != k_high_resolution_height))
		return DDENUMRET_OK;

	DDPIXELFORMAT format = mode->ddpfPixelFormat;

	if (format.dwRGBBitCount != 16)
		return DDENUMRET_OK;

	int i;

	set_pixel_masks(format.dwRBitMask, format.dwGBitMask, format.dwBBitMask);
	for (i = 0; i < k_game_graphics_mode_count; i++)
	{
		if (mode->dwWidth == g_game_graphics_modes[i].width && mode->dwHeight == g_game_graphics_modes[i].height)
			g_game_graphics_modes[i].is_available = true;
	}
	return DDENUMRET_OK;
}

static void set_pixel_masks(IDirectDraw7* direct_draw, IDirectDrawSurface7* surface)
{
	t_pixel_format format;

	direct_draw->EnumDisplayModes(0, NULL, NULL, check_display_mode_bits);
	surface->GetPixelFormat(&format);
	if (format.dwRGBBitCount == 16)
		set_pixel_masks(format.dwRBitMask, format.dwGBitMask, format.dwBBitMask);
}

static void create_surfaces()
{
	static bool           desktop_is_known = false;
	t_surface_description description;
	HRESULT               result;

	set_primary_surface(description);
	result = g_direct_draw->CreateSurface(&description, &g_primary_surface, NULL);
	if (g_primary_surface == NULL)
		return;
	if (!desktop_is_known)
	{
		DDPIXELFORMAT desktop_format;

		desktop_is_known = true;
		clear(description);
		g_primary_surface->GetSurfaceDesc(&description);
		g_desktop_size.x = description.dwWidth;
		g_desktop_size.y = description.dwHeight;
		desktop_format.dwSize = sizeof(desktop_format);
		g_primary_surface->GetPixelFormat(&desktop_format);
		g_desktop_color_bits = desktop_format.dwRGBBitCount;
	}
	if (!g_full_screen)
	{
		result = g_direct_draw->CreateClipper(0, &g_clipper, NULL);
		result = g_clipper->SetHWnd(0, g_main_window);
	}
	create_back_buffer();
	if (g_back_buffer != NULL && g_clipper != NULL)
		g_primary_surface->SetClipper(g_clipper);
	if (g_full_screen)
	{
		g_paint_directly = true;
		return;
	}

	t_pixel_format surface_format;

	g_primary_surface->GetPixelFormat(&surface_format);
	g_paint_directly = surface_format.dwRGBBitCount == 16 || surface_format.dwRGBBitCount == 15;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance, LPSTR command_line, int show_command)
{
	HRESULT result; // Never read

	timeBeginPeriod(1);
	g_instance = instance;
	g_show_command = show_command;
	if (!create_mutex())
		return EXIT_SUCCESS;
	if (g_windows_game == NULL)
		return EXIT_SUCCESS;
	g_windows_game->create_arguments_map(command_line);
	read_product_version();
	g_windows_game->create_window();
	if (g_main_window == NULL)
		return EXIT_SUCCESS;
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
	result = DirectDrawCreateEx(NULL, reinterpret_cast<void**>(&g_direct_draw), IID_IDirectDraw7, NULL);
	if (g_direct_draw != NULL)
	{
		g_direct_draw->SetCooperativeLevel(g_main_window, DDSCL_NORMAL);
		g_full_screen = false;
	}
	create_surfaces();
	set_pixel_masks(g_direct_draw, g_primary_surface);
	g_direct_paint_buffer.reset(new t_direct_surface_16(k_paint_buffer_width, k_paint_buffer_height, g_direct_draw,
	                                                    g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask));
	g_paint_buffer = new t_dib_section<unsigned short>(k_paint_buffer_width, k_paint_buffer_height, g_red_16_bit_mask,
	                                                   g_green_16_bit_mask, g_blue_16_bit_mask);
	g_windows_game->run();
	timeEndPeriod(1);
	return EXIT_SUCCESS;
}

t_screen_rect get_main_window_rect()
{
	POINT origin;
	RECT  rect;

	origin.x = 0;
	origin.y = 0;
	ClientToScreen(g_main_window, &origin);
	GetClientRect(g_main_window, &rect);
	DEBUG_MESSAGE(format_string("get_main_window_rect: %i, %i, %i, %i, %i, %i\n", origin.x, origin.y, rect.left,
	                            rect.top, rect.right, rect.bottom).c_str());
	return t_screen_rect(origin.x, origin.y, origin.x + rect.right, origin.y + rect.bottom);
}

void get_main_window_visible_rects(std::vector<t_screen_rect>& rects)
{
	t_window* main_window = t_window::get_main_window();
	RECT      windows_rect = to_windows_rect(main_window->get_screen_rect());

	if (g_clipper == NULL)
	{
		rects.push_back(main_window->get_screen_rect());
		return;
	}

	DWORD size;

	if (g_clipper->GetClipList(&windows_rect, NULL, &size) != DD_OK)
		return;

	RGNDATA* data = static_cast<RGNDATA*>(malloc(size));
	RECT*    visible_rects;
	int      i;

	g_clipper->GetClipList(&windows_rect, data, &size);
	visible_rects = reinterpret_cast<RECT*>(data->Buffer);
	rects.clear();
	for (i = 0; i < data->rdh.nCount; i++)
		rects.push_back(from_windows_rect(visible_rects[i]));
	free(data);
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
	if (g_paint_directly)
	{
		int                    width = g_direct_paint_buffer->get_width();
		int                    height = g_direct_paint_buffer->get_height();
		t_direct_paint_surface surface(g_paint_offset, g_paint_surface, g_direct_paint_buffer->get_surface(), origin,
		                               t_screen_rect(0, 0, width, height));

		paint_window(window, surface, rect);
	}
	else
	{
		int                    width = g_paint_buffer->get_width();
		int                    height = g_paint_buffer->get_height();
		t_window_paint_surface surface(g_paint_offset, g_paint_surface, origin, t_screen_rect(0, 0, width, height),
		                               g_paint_buffer);

		paint_window(window, surface, rect);
	}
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
	if (g_paint_directly)
	{
		int                             width = g_direct_paint_buffer->get_width();
		int                             height = g_direct_paint_buffer->get_height();
		t_buffered_direct_paint_surface surface(g_paint_offset, g_paint_surface, g_direct_paint_buffer->get_surface(),
		                                        origin, t_screen_rect(0, 0, width, height));

		paint_transparency(window, surface, rect);
	}
	else
	{
		int                             width = g_paint_buffer->get_width();
		int                             height = g_paint_buffer->get_height();
		t_buffered_window_paint_surface surface(g_paint_offset, g_paint_surface, origin,
		                                        t_screen_rect(0, 0, width, height), g_paint_buffer);

		paint_transparency(window, surface, rect);
	}
}

// Never called: the game leaves by t_game_application::exit. Gives back the
// surfaces, DirectDraw and COM.
void shut_down()
{
	if (g_clipper != NULL)
	{
		g_clipper->Release();
		g_clipper = NULL;
	}
	if (g_primary_surface != NULL)
	{
		g_primary_surface->Release();
		g_primary_surface = NULL;
	}
	if (g_back_buffer != NULL)
	{
		g_back_buffer->Release();
		g_back_buffer = NULL;
	}
	g_direct_draw->Release();
	g_direct_draw = NULL;
	CoUninitialize();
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

static void release_surfaces()
{
	if (g_clipper != NULL)
	{
		g_primary_surface->SetClipper(NULL);
		g_clipper->Release();
		g_clipper = NULL;
	}
	if (g_primary_surface != NULL)
	{
		g_primary_surface->Release();
		g_primary_surface = NULL;
	}
	if (g_back_buffer != NULL)
	{
		g_back_buffer->Release();
		g_back_buffer = NULL;
	}
}

// A window may only be shown on a desktop that is large enough and has more than 256 colors.
void set_resolution(int width, int height, bool repaint, bool full_screen)
{
	if (width == g_current_resolution.x && height == g_current_resolution.y && full_screen == g_full_screen && !g_desktop_has_changed)
		return;

	t_window* main_window = t_window::get_main_window();

	g_changing_resolutions = true;
	g_current_resolution.x = width;
	g_current_resolution.y = height;
	if (width + 10 > g_desktop_size.x || height + 60 > g_desktop_size.y)
		full_screen = true;
	if (g_primary_surface != NULL && g_desktop_color_bits <= 8)
		full_screen = true;
	main_window->set_visible(false);
	if (full_screen != g_full_screen || g_was_inactive || g_desktop_has_changed)
	{
		g_full_screen = full_screen;
		release_surfaces();
		g_was_inactive = false;
		if (full_screen)
		{
			SetWindowLong(g_main_window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
			SetWindowLong(g_main_window, GWL_EXSTYLE, WS_EX_TOPMOST);
			g_direct_draw->SetCooperativeLevel(g_main_window, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT);
			g_paint_directly = true;
		}
		else
		{
			SetWindowLong(g_main_window, GWL_STYLE, WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE);
			SetWindowLong(g_main_window, GWL_EXSTYLE, 0);
			g_direct_draw->SetCooperativeLevel(g_main_window, DDSCL_NORMAL);
			create_surfaces();
		}
	}
	if (full_screen)
	{
		release_surfaces();
		if (g_direct_draw->SetDisplayMode(width, height, 16, 0, 0) == DDERR_INVALIDMODE)
			g_direct_draw->SetDisplayMode(width, height, 15, 0, 0);
		create_surfaces();
	}

	RECT window_rect;
	RECT rect;

	GetWindowRect(g_main_window, &window_rect);
	rect.left = 0;
	rect.top = 0;
	rect.right = width;
	rect.bottom = height;
	if (full_screen)
	{
		AdjustWindowRectEx(&rect, WS_POPUP | WS_VISIBLE, TRUE, 0);
		window_rect = rect;
	}
	else
	{
		AdjustWindowRectEx(&rect, WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE, TRUE, 0);

		int window_width = rect.right - rect.left;
		int window_height = rect.bottom - rect.top;

		int x = GetSystemMetrics(SM_CXSCREEN) / 2 - window_width / 2;
		int y = GetSystemMetrics(SM_CYSCREEN) / 2 - window_height / 2;

		window_rect.left = x;
		window_rect.top = y;
		if (window_rect.left < 0)
			window_rect.left = 0;
		if (window_rect.top < 0)
			window_rect.top = 0;
	}
	main_window->set_visible(true);
	g_changing_resolutions = false;
	MoveWindow(g_main_window, window_rect.left, window_rect.top, rect.right - rect.left, rect.bottom - rect.top, repaint);
}

void fatal_error(std::string const& message)
{
	MessageBox(NULL, message.c_str(), "Fatal Error", MB_OK | MB_ICONSTOP);
	exit(EXIT_SUCCESS);
}

std::string get_current_folder()
{
	char buffer[512];

	getcwd(buffer, sizeof(buffer));
	return buffer;
}

bool is_game_inactive()
{
	return g_is_inactive;
}

bool run_program(std::string const& command_line)
{
	STARTUPINFO         startup_info;
	PROCESS_INFORMATION process;
	char*               buffer;
	bool                result;

	memset(&startup_info, 0, sizeof(startup_info));
	startup_info.cb = sizeof(startup_info);
	memset(&process, 0, sizeof(process));
	buffer = new char[command_line.size() + 1];
	strcpy(buffer, command_line.c_str());
	result = CreateProcess(NULL, buffer, NULL, NULL, FALSE, 0, NULL, NULL, &startup_info, &process) != 0;
	delete[] buffer;
	return result;
}

std::string get_product_version()
{
	return g_product_version;
}

void create_empty_file(std::string const& name)
{
	int file = _open(name.c_str(), _O_CREAT | _O_EXCL | _O_RDWR, _S_IREAD | _S_IWRITE);

	if (file >= 0)
		_close(file);
}
