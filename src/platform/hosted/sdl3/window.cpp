// The window, its 16-bit screen and its input through SDL3, with the replay, the recording and the screenshots:
// platform/window.h and platform/screen.h.
#include "platform/screen.h"
#include "platform/window.h"

#include "../host.h"
#include "../input_replay.h"
#include "../session.h"
#include "../system.h"
#include "../window.h"
#include "../writer.h"

#include "platform/keys.h"
#include "platform/notice.h"

#include <SDL3/SDL.h>
#include <zlib.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <memory>
#include <unistd.h>
#include <utility>
#include <vector>

namespace platform::window
{
namespace
{
	using t_kind = t_replay_action::t_kind;

	// A key of SDL and the virtual key of Windows that the game knows it by.
	struct t_key
	{
		SDL_Scancode scancode;
		i32          virtual_key;
	};

	// The keys of a US keyboard. Letters and digits follow below the table.
	t_key const k_keys[] = {
		{ SDL_SCANCODE_ESCAPE, VK_ESCAPE },
		{ SDL_SCANCODE_MINUS, VK_OEM_MINUS },
		{ SDL_SCANCODE_EQUALS, VK_OEM_PLUS },
		{ SDL_SCANCODE_BACKSPACE, VK_BACK },
		{ SDL_SCANCODE_TAB, VK_TAB },
		{ SDL_SCANCODE_LEFTBRACKET, VK_OEM_4 },
		{ SDL_SCANCODE_RIGHTBRACKET, VK_OEM_6 },
		{ SDL_SCANCODE_RETURN, VK_RETURN },
		{ SDL_SCANCODE_LCTRL, VK_CONTROL },
		{ SDL_SCANCODE_SEMICOLON, VK_OEM_1 },
		{ SDL_SCANCODE_APOSTROPHE, VK_OEM_7 },
		{ SDL_SCANCODE_GRAVE, VK_OEM_3 },
		{ SDL_SCANCODE_LSHIFT, VK_SHIFT },
		{ SDL_SCANCODE_BACKSLASH, VK_OEM_5 },
		{ SDL_SCANCODE_COMMA, VK_OEM_COMMA },
		{ SDL_SCANCODE_PERIOD, VK_OEM_PERIOD },
		{ SDL_SCANCODE_SLASH, VK_OEM_2 },
		{ SDL_SCANCODE_RSHIFT, VK_SHIFT },
		{ SDL_SCANCODE_KP_MULTIPLY, VK_MULTIPLY },
		{ SDL_SCANCODE_LALT, VK_MENU },
		{ SDL_SCANCODE_SPACE, VK_SPACE },
		{ SDL_SCANCODE_CAPSLOCK, VK_CAPITAL },
		{ SDL_SCANCODE_F1, VK_F1 },
		{ SDL_SCANCODE_F2, VK_F2 },
		{ SDL_SCANCODE_F3, VK_F3 },
		{ SDL_SCANCODE_F4, VK_F4 },
		{ SDL_SCANCODE_F5, VK_F5 },
		{ SDL_SCANCODE_F6, VK_F6 },
		{ SDL_SCANCODE_F7, VK_F7 },
		{ SDL_SCANCODE_F8, VK_F8 },
		{ SDL_SCANCODE_F9, VK_F9 },
		{ SDL_SCANCODE_F10, VK_F10 },
		{ SDL_SCANCODE_F11, VK_F11 },
		{ SDL_SCANCODE_F12, VK_F12 },
		{ SDL_SCANCODE_NUMLOCKCLEAR, VK_NUMLOCK },
		{ SDL_SCANCODE_SCROLLLOCK, VK_SCROLL },
		{ SDL_SCANCODE_PAUSE, VK_PAUSE },
		{ SDL_SCANCODE_KP_7, VK_NUMPAD7 },
		{ SDL_SCANCODE_KP_8, VK_NUMPAD8 },
		{ SDL_SCANCODE_KP_9, VK_NUMPAD9 },
		{ SDL_SCANCODE_KP_MINUS, VK_SUBTRACT },
		{ SDL_SCANCODE_KP_4, VK_NUMPAD4 },
		{ SDL_SCANCODE_KP_5, VK_NUMPAD5 },
		{ SDL_SCANCODE_KP_6, VK_NUMPAD6 },
		{ SDL_SCANCODE_KP_PLUS, VK_ADD },
		{ SDL_SCANCODE_KP_1, VK_NUMPAD1 },
		{ SDL_SCANCODE_KP_2, VK_NUMPAD2 },
		{ SDL_SCANCODE_KP_3, VK_NUMPAD3 },
		{ SDL_SCANCODE_KP_0, VK_NUMPAD0 },
		{ SDL_SCANCODE_KP_PERIOD, VK_DECIMAL },
		{ SDL_SCANCODE_KP_ENTER, VK_RETURN },
		{ SDL_SCANCODE_RCTRL, VK_CONTROL },
		{ SDL_SCANCODE_KP_DIVIDE, VK_DIVIDE },
		{ SDL_SCANCODE_RALT, VK_MENU },
		{ SDL_SCANCODE_HOME, VK_HOME },
		{ SDL_SCANCODE_UP, VK_UP },
		{ SDL_SCANCODE_PAGEUP, VK_PRIOR },
		{ SDL_SCANCODE_LEFT, VK_LEFT },
		{ SDL_SCANCODE_RIGHT, VK_RIGHT },
		{ SDL_SCANCODE_END, VK_END },
		{ SDL_SCANCODE_DOWN, VK_DOWN },
		{ SDL_SCANCODE_PAGEDOWN, VK_NEXT },
		{ SDL_SCANCODE_INSERT, VK_INSERT },
		{ SDL_SCANCODE_DELETE, VK_DELETE },
	};

	// 0 for a key that the game has no number for.
	i32 virtual_key_of(SDL_Scancode scancode)
	{
		if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z)
			return 'A' + (scancode - SDL_SCANCODE_A);
		if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9)
			return '1' + (scancode - SDL_SCANCODE_1);
		if (scancode == SDL_SCANCODE_0)
			return '0';
		for (t_key const& key : k_keys)
		{
			if (key.scancode == scancode)
				return key.virtual_key;
		}
		return 0;
	}

	// The key of a US keyboard, by which the game knows its keys, that stands for the pressed one. The player's
	// own settings decide:
	//
	//   a key that types nothing   what it does (Escape and Caps Lock swapped)
	//   a letter, digit or sign    the US key of its unshifted character, in a layout without Latin letters the
	//                              key's place
	//   any other sign             the key's place on the keyboard
	//
	// So a shortcut is the letter printed on the key in every Latin layout.
	SDL_Scancode game_key(SDL_KeyboardEvent const& event)
	{
		if ((event.key & SDLK_SCANCODE_MASK) != 0)
			return static_cast<SDL_Scancode>(event.key & ~SDLK_SCANCODE_MASK);
		if (event.key == SDLK_LEFT_TAB)
			return SDL_SCANCODE_TAB;
		if (event.key == SDLK_UNKNOWN || event.key > 0x7f)
			return event.scancode;

		// The US layout itself, whatever the host's is.
		static char const         k_signs[] = "-=[]\\;'`,./";
		static SDL_Scancode const k_sign_keys[] = {
			SDL_SCANCODE_MINUS, SDL_SCANCODE_EQUALS, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_RIGHTBRACKET,
			SDL_SCANCODE_BACKSLASH, SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_APOSTROPHE, SDL_SCANCODE_GRAVE,
			SDL_SCANCODE_COMMA, SDL_SCANCODE_PERIOD, SDL_SCANCODE_SLASH,
		};
		char const character = static_cast<char>(event.key);

		if (character >= 'a' && character <= 'z')
			return static_cast<SDL_Scancode>(SDL_SCANCODE_A + (character - 'a'));
		if (character >= '1' && character <= '9')
			return static_cast<SDL_Scancode>(SDL_SCANCODE_1 + (character - '1'));
		switch (character)
		{
		case '0':
			return SDL_SCANCODE_0;
		case ' ':
			return SDL_SCANCODE_SPACE;
		case SDLK_ESCAPE:
			return SDL_SCANCODE_ESCAPE;
		case SDLK_TAB:
			return SDL_SCANCODE_TAB;
		case SDLK_BACKSPACE:
			return SDL_SCANCODE_BACKSPACE;
		case SDLK_RETURN:
			return SDL_SCANCODE_RETURN;
		case SDLK_DELETE:
			return SDL_SCANCODE_DELETE;
		}
		for (i32 i = 0; k_signs[i] != 0; ++i)
		{
			if (k_signs[i] == character)
				return k_sign_keys[i];
		}
		return event.scancode;
	}

	// What a held physical key was when it went down: its release is the same key even if the layout was switched
	// in between.
	SDL_Scancode g_held[SDL_SCANCODE_COUNT];

	SDL_Scancode held_key(SDL_KeyboardEvent const& event)
	{
		if (event.scancode >= SDL_SCANCODE_COUNT)
			return event.scancode;

		SDL_Scancode& held = g_held[event.scancode];

		if (event.down)
		{
			if (!event.repeat || held == SDL_SCANCODE_UNKNOWN)
				held = game_key(event);
			return held;
		}

		SDL_Scancode const released = held != SDL_SCANCODE_UNKNOWN ? held : game_key(event);

		held = SDL_SCANCODE_UNKNOWN;
		return released;
	}

	// The character the key types with the modifiers that are down, AltGr among them; 0 for a key that types none.
	std::uint32_t typed_by(SDL_KeyboardEvent const& event)
	{
		if ((event.key & SDLK_SCANCODE_MASK) != 0 || (event.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT)) != 0)
			return 0;

		SDL_Keycode const character = SDL_GetKeyFromScancode(event.scancode, event.mod, false);

		if ((character & (SDLK_SCANCODE_MASK | SDLK_EXTENDED_MASK)) != 0)
			return 0;
		return character < 0x20 || character == 0x7f ? 0 : character;
	}

	// The characters of Windows-1252 from 0x80 to 0x9f, the game's code page; the others are Unicode's own.
	std::uint16_t const k_code_page_80[32] = {
		0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
		0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178,
	};

	// 0 if the game's code page has no such character.
	i32 in_code_page(std::uint32_t character)
	{
		if (character < 0x80 || (character >= 0xa0 && character <= 0xff))
			return static_cast<i32>(character);
		for (i32 i = 0; i < 32; ++i)
		{
			if (k_code_page_80[i] == character)
				return 0x80 + i;
		}
		return 0;
	}

	// --- The screen --------------------------------------------------------------------------------------------

	SDL_Window*   g_window = nullptr;
	SDL_Renderer* g_renderer = nullptr;
	SDL_Texture*  g_texture = nullptr;
	std::string   g_title;
	i32           g_width = 0;
	i32           g_height = 0;
	// The pixels that the player sees, and the handler of a crash writes: never moved while the size stays.
	std::vector<std::uint16_t> g_screen;
	bool                       g_dirty = false;
	std::uint64_t              g_changed_at = 0;
	bool                       g_sdl_video = false;

	// --- Input -------------------------------------------------------------------------------------------------

	std::deque<t_event> g_events;
	bool                g_down[256];
	i32                 g_mouse_x = 0;
	i32                 g_mouse_y = 0;
	bool                g_left_down = false;
	bool                g_right_down = false;
	bool                g_active = false;

	// Windows' rule of the double click: a second press of the same button within half a second and a square of
	// 4x4 pixels around the first.
	std::uint32_t const k_double_click_time = 500;

	struct t_press
	{
		bool          is_right;
		std::uint32_t time;
		i32           x;
		i32           y;
	};

	// The press that the next one can double.
	std::optional<t_press> g_last_press;

	struct t_replay
	{
		std::vector<t_replay_action> actions;
		std::size_t                  next = 0;
	};

	std::optional<t_replay> g_replay;
	std::uint32_t           g_replay_start = 0;
	std::string             g_shot_prefix;

	std::uint32_t const k_least_advance = 4;

	// A recording: the host's input waits in pending and reaches the game at the first look for an event in the
	// next millisecond of the game's clock, where a replay of the recording gives it the same input. The file is
	// packed when its name ends in .gz. The writer writes to it, so it closes after the writer has gone.
	struct t_recording
	{
		std::FILE*                   plain = nullptr;
		gzFile                       packed = nullptr;
		std::vector<t_replay_action> pending;
		std::optional<std::uint32_t> last_look;
		std::uint32_t                last_flush = 0;
		std::unique_ptr<t_writer>    writer;
	};

	std::optional<t_recording> g_recording;

	// The writer packs and writes the lines.
	void write_recording(std::string const& text)
	{
		if (g_recording->packed != nullptr)
		{
			gzwrite(g_recording->packed, const_cast<char*>(text.data()), static_cast<u32>(text.size()));
			gzflush(g_recording->packed, Z_SYNC_FLUSH);
		}
		else
		{
			std::fwrite(text.data(), 1, text.size(), g_recording->plain);
			std::fflush(g_recording->plain);
		}
	}

	// Leaves nothing unwritten, for the end of the program or a crash.
	void finish_recording()
	{
		if (g_recording && g_recording->writer)
			g_recording->writer->finish();
	}

	t_event mouse_event(t_event_kind kind)
	{
		t_event event = {};

		event.kind = kind;
		event.x = g_mouse_x;
		event.y = g_mouse_y;
		event.left_button = g_left_down;
		event.right_button = g_right_down;
		event.control_key = g_down[VK_CONTROL];
		event.shift_key = g_down[VK_SHIFT];
		return event;
	}

	void key_event(t_event_kind kind, i32 key)
	{
		t_event event = {};

		event.kind = kind;
		event.key = key;
		g_events.push_back(event);
	}

	void mouse_move(i32 x, i32 y)
	{
		g_mouse_x = x;
		g_mouse_y = y;
		g_events.push_back(mouse_event(k_event_mouse_move));
	}

	void mouse_button(bool is_right, bool is_down, i32 x, i32 y)
	{
		g_mouse_x = x;
		g_mouse_y = y;
		(is_right ? g_right_down : g_left_down) = is_down;
		if (!is_down)
		{
			g_events.push_back(mouse_event(is_right ? k_event_right_button_up : k_event_left_button_up));
			return;
		}

		std::uint32_t const now = host::clock_unread();
		bool const          doubled = g_last_press && g_last_press->is_right == is_right
		                  && now - g_last_press->time <= k_double_click_time && std::abs(x - g_last_press->x) <= 2
		                  && std::abs(y - g_last_press->y) <= 2;

		g_last_press = doubled ? std::nullopt : std::optional(t_press { is_right, now, x, y });
		if (is_right)
			g_events.push_back(mouse_event(doubled ? k_event_right_double_click : k_event_right_button_down));
		else
			g_events.push_back(mouse_event(doubled ? k_event_left_double_click : k_event_left_button_down));
	}

	// A key goes down or up, and types what Windows makes of it: the character of the player's layout, or the
	// control character of Return, Backspace, Tab, Escape and of a letter with Ctrl. With Alt it types nothing.
	void key_change(SDL_Scancode scancode, bool is_down, std::uint32_t typed)
	{
		i32 const key = virtual_key_of(scancode);

		if (key == 0)
			return;
		g_down[key] = is_down;
		key_event(is_down ? k_event_key_down : k_event_key_up, key);
		if (!is_down || g_down[VK_MENU])
			return;

		i32 character = in_code_page(typed);

		if (typed != 0 && character == 0)
			report("character", "the game's code page has no U+%04X", static_cast<u32>(typed));
		if (key == VK_RETURN || key == VK_BACK || key == VK_TAB || key == VK_ESCAPE)
			character = key;
		else if (g_down[VK_CONTROL] && key >= 'A' && key <= 'Z')
			character = key - 'A' + 1;
		if (character != 0)
			key_event(k_event_character, character);
	}

	void activate(bool is_active)
	{
		t_event event = {};

		if (g_active == is_active)
			return;
		g_active = is_active;
		event.kind = is_active ? k_event_activate : k_event_deactivate;
		g_events.push_back(event);
	}

	bool save_screen(std::string const& path);

	// One action of a replay or of the host's input, as the game sees it.
	void apply(t_replay_action const& action)
	{
		switch (action.kind)
		{
		case t_kind::move:
			mouse_move(action.x, action.y);
			break;
		case t_kind::left_down:
		case t_kind::left_up:
		case t_kind::right_down:
		case t_kind::right_up:
			if (action.x != g_mouse_x || action.y != g_mouse_y)
				mouse_move(action.x, action.y);
			mouse_button(action.kind == t_kind::right_down || action.kind == t_kind::right_up,
                action.kind == t_kind::left_down || action.kind == t_kind::right_down, action.x, action.y);
			break;
		case t_kind::key_down:
		case t_kind::key_up:
		{
			SDL_Scancode const scancode = SDL_GetScancodeFromName(action.name.c_str());

			if (virtual_key_of(scancode) == 0)
				report("key", "replay line %d: the game has no key %s", action.line, action.name.c_str());
			key_change(scancode, action.kind == t_kind::key_down, action.typed);
			break;
		}
		case t_kind::type:
			for (char character : action.name)
				key_event(k_event_character, static_cast<u8>(character));
			break;
		case t_kind::shot:
		{
			std::string const path = g_shot_prefix + action.name + ".bmp";

			if (g_shot_prefix.empty())
				report("screenshot", "replay line %d: shot without HOMM4_SCREENSHOT", action.line);
			else if (!save_screen(path))
				report("screenshot", "cannot write %s", path.c_str());
			break;
		}
		case t_kind::close:
		{
			t_event event = {};

			event.kind = k_event_close;
			g_events.push_back(event);
			break;
		}
		case t_kind::exit:
			host::log("replay line %d: exit %d", action.line, action.status);
			finish_recording();
			std::fflush(nullptr);
			std::_Exit(host::reported() ? host::k_reported_status : action.status);
		case t_kind::focus_lost:
		case t_kind::focus_gained:
			activate(action.kind == t_kind::focus_gained);
			break;
		case t_kind::advance:
			host::advance_clock(static_cast<std::uint32_t>(action.amount));
			break;
		case t_kind::date:
			break;
		}
	}

	// A replay that is also recorded gives its actions as the host's input (the test of the recording): they reach
	// the game through the recording.
	void run_replay(t_replay& replay, std::uint32_t now)
	{
		while (replay.next < replay.actions.size() && replay.actions[replay.next].time <= now)
		{
			t_replay_action const& action = replay.actions[replay.next++];

			if (!g_recording)
				apply(action);
			else if (action.kind != t_kind::date)
				g_recording->pending.push_back(action);
		}
	}

	// The pending input goes to the game at the first look of a millisecond: a replay gives an action at the first
	// look at or after its time, and that is the same look.
	void run_recording(t_recording& recording, std::uint32_t now)
	{
		if (recording.last_look == now)
			return;
		recording.last_look = now;

		bool flush = false;

		// The time the game spent computing since the last step.
		if (std::uint32_t const lag = host::clock_lag(); lag >= k_least_advance)
		{
			t_replay_action advance;

			advance.kind = t_kind::advance;
			advance.amount = lag;
			recording.pending.insert(recording.pending.begin(), advance);
		}
		for (t_replay_action& action : recording.pending)
		{
			action.time = now;
			recording.writer->add(format_action(action) + "\n");
			apply(action);
			flush = flush || (action.kind != t_kind::move && action.kind != t_kind::advance);
		}
		recording.pending.clear();
		if (flush || now - recording.last_flush >= 1000)
		{
			// A replay that is recorded repeats its memory too, so it waits.
			if (g_replay)
				recording.writer->finish();
			else
				recording.writer->flush();
			recording.last_flush = now;
		}
	}

	// The host's input: through the recording, or to the game at once.
	void host_input(t_replay_action const& action)
	{
		if (g_replay)
			return;
		// Moves between two looks are one, as Windows makes them: a mouse that reports a thousand times a second
		// must not leave the game a queue of places to draw its pointer at.
		if (!g_recording)
		{
			if (action.kind == t_kind::move && !g_events.empty() && g_events.back().kind == k_event_mouse_move)
				g_events.pop_back();
			apply(action);
			return;
		}

		std::vector<t_replay_action>& pending = g_recording->pending;

		if (action.kind == t_kind::move && !pending.empty() && pending.back().kind == t_kind::move)
		{
			pending.back() = action;
			return;
		}
		pending.push_back(action);
	}

	t_replay_action host_action(t_kind kind, i32 x = 0, i32 y = 0)
	{
		t_replay_action action;

		action.kind = kind;
		action.x = std::clamp(x, 0, std::max(g_width - 1, 0));
		action.y = std::clamp(y, 0, std::max(g_height - 1, 0));
		return action;
	}

	void host_events()
	{
		static bool closing = false;
		SDL_Event   event;

		while (g_sdl_video && SDL_PollEvent(&event))
		{
			switch (event.type)
			{
			// Closing the last window also sends SDL_EVENT_QUIT; the game hears of it once.
			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				closing = true;
				host_input(host_action(t_kind::close));
				break;
			case SDL_EVENT_QUIT:
				if (!closing)
					host_input(host_action(t_kind::close));
				closing = false;
				break;
			// The screen keeps its pixels, so a window that was covered or has another size is shown again and
			// not painted again by the game.
			case SDL_EVENT_WINDOW_EXPOSED:
			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
				g_dirty = true;
				break;
			case SDL_EVENT_WINDOW_RESTORED:
			case SDL_EVENT_WINDOW_MAXIMIZED:
				g_dirty = true;
				break;
			case SDL_EVENT_WINDOW_FOCUS_GAINED:
			case SDL_EVENT_WINDOW_FOCUS_LOST:
				host_input(host_action(event.type == SDL_EVENT_WINDOW_FOCUS_GAINED ? t_kind::focus_gained
				                                                                   : t_kind::focus_lost));
				break;
			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP:
			{
				SDL_Scancode const scancode = held_key(event.key);

				// AltGr, the Windows key, media keys: the game has none of them.
				if (virtual_key_of(scancode) == 0)
					break;

				t_replay_action action = host_action(event.key.down ? t_kind::key_down : t_kind::key_up);

				action.name = SDL_GetScancodeName(scancode);
				if (event.key.down)
					action.typed = typed_by(event.key);
				host_input(action);
				break;
			}
			case SDL_EVENT_MOUSE_MOTION:
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP:
			{
				// Render coordinates are the game's screen; outside the picture they hold to its edge. The pointer is
				// at the middle of its pixel of the window, which shows the pixel of the game that the scaling took
				// there.
				bool const is_motion = event.type == SDL_EVENT_MOUSE_MOTION;

				if (is_motion)
				{
					event.motion.x += 0.5f;
					event.motion.y += 0.5f;
				}
				else
				{
					event.button.x += 0.5f;
					event.button.y += 0.5f;
				}
				SDL_ConvertEventToRenderCoordinates(g_renderer, &event);

				i32 const x = static_cast<i32>(SDL_floorf(is_motion ? event.motion.x : event.button.x));
				i32 const y = static_cast<i32>(SDL_floorf(is_motion ? event.motion.y : event.button.y));

				if (is_motion)
					host_input(host_action(t_kind::move, x, y));
				else if (event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT)
				{
					bool const is_right = event.button.button == SDL_BUTTON_RIGHT;
					bool const is_down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;

					host_input(host_action(is_right ? (is_down ? t_kind::right_down : t_kind::right_up)
					                                : (is_down ? t_kind::left_down : t_kind::left_up),
                            x, y));
				}
				break;
			}
			default:
				break;
			}
		}
	}

	// Reads a script, packed or not. A recording cut short by a crash ends at its last whole line.
	bool read_file(std::string const& path, std::string& text)
	{
		gzFile file = gzopen(path.c_str(), "rb");

		if (file == nullptr)
			return false;

		char buffer[65536];
		i32  got;

		while ((got = gzread(file, buffer, sizeof(buffer))) > 0)
			text.append(buffer, static_cast<std::size_t>(got));
		gzclose(file);
		if (got < 0)
			text.erase(text.rfind('\n') == std::string::npos ? 0 : text.rfind('\n') + 1);
		return true;
	}

	// The script that HOMM4_INPUT_REPLAY names, read when it is first asked for: the game asks for the date before
	// the program's main runs.
	struct t_script
	{
		std::vector<t_replay_action> actions;
		std::string                  error;
	};

	t_script const& script_of_replay()
	{
		static t_script const& script = *new t_script([] {
			t_script          result;
			std::string const path = host::environment("HOMM4_INPUT_REPLAY");
			std::string       text;

			if (!read_file(path, text))
				result.error = "cannot read " + path;
			else if (!parse_replay(text, result.actions, result.error))
				result.error = path + ": " + result.error;
			return result;
		}());

		return script;
	}

	// The header of a 24-bit BMP of the screen's size.
	void bmp_header(u8* header)
	{
		std::uint32_t const image_bytes = static_cast<std::uint32_t>(g_width * 3 * g_height);
		auto                put32 = [&](i32 at, std::uint32_t value) {
            for (i32 i = 0; i < 4; ++i)
                header[at + i] = static_cast<u8>(value >> (8 * i));
        };

		std::memset(header, 0, 54);
		header[0] = 'B';
		header[1] = 'M';
		put32(2, 54 + image_bytes);
		put32(10, 54);
		put32(14, 40);
		put32(18, static_cast<std::uint32_t>(g_width));
		put32(22, static_cast<std::uint32_t>(g_height));
		header[26] = 1;
		header[28] = 24;
		put32(34, image_bytes);
	}

	// One row of the screen as the BMP has it: blue, green, red.
	void bmp_row(i32 y, u8* row)
	{
		std::uint16_t const* pixels = &g_screen[static_cast<std::size_t>(y * g_width)];

		for (i32 x = 0; x < g_width; ++x)
		{
			i32 const r = (pixels[x] >> 11) & 0x1f;
			i32 const g = (pixels[x] >> 5) & 0x3f;
			i32 const b = pixels[x] & 0x1f;

			row[x * 3 + 0] = static_cast<u8>((b << 3) | (b >> 2));
			row[x * 3 + 1] = static_cast<u8>((g << 2) | (g >> 4));
			row[x * 3 + 2] = static_cast<u8>((r << 3) | (r >> 2));
		}
	}

	i32 const k_widest_screen = 1280;

	bool save_screen(std::string const& path)
	{
		std::FILE* file = std::fopen(path.c_str(), "wb");

		if (file == nullptr)
			return false;

		u8 header[54];
		u8 row[k_widest_screen * 3];

		bmp_header(header);
		std::fwrite(header, 1, sizeof(header), file);
		for (i32 y = g_height - 1; y >= 0; --y)
		{
			bmp_row(y, row);
			std::fwrite(row, 1, static_cast<std::size_t>(g_width * 3), file);
		}
		return std::fclose(file) == 0;
	}

	// With a person at the controls the screen goes to the window at most once in this time. A replay shows every
	// change at every wait, so that it does the same work in every run.
	std::uint64_t const k_present_interval = 4000000; // nanoseconds
	std::uint64_t const k_standing = 4000000;
	std::uint64_t       g_last_present = 0;
}

bool startup(std::string const& record_path, std::string const& screenshot_prefix)
{
	g_shot_prefix = screenshot_prefix;
	g_replay_start = host::clock_unread();
	if (host::unattended())
	{
		t_script const& script = script_of_replay();

		if (!script.error.empty())
		{
			host::log("HOMM4_INPUT_REPLAY: %s", script.error.c_str());
			return false;
		}
		g_replay.emplace();
		g_replay->actions = script.actions;
	}
	if (!record_path.empty())
	{
		bool const   is_packed = record_path.size() > 3 && record_path.compare(record_path.size() - 3, 3, ".gz") == 0;
		t_recording& recording = g_recording.emplace();

		if (is_packed)
			recording.packed = gzopen(record_path.c_str(), "wb6");
		else
			recording.plain = std::fopen(record_path.c_str(), "w");
		if (recording.packed == nullptr && recording.plain == nullptr)
		{
			host::log("HOMM4_INPUT_RECORD: cannot write %s", record_path.c_str());
			g_recording.reset();
			return false;
		}
		recording.writer = std::make_unique<t_writer>(write_recording);
		recording.writer->add("# Heroes IV input, recorded from the game's start (docs/porting.md)\n");

		t_replay_action date;

		date.kind = t_kind::date;
		date.amount = host::start_date();
		recording.writer->add(format_action(date) + "\n");
		recording.writer->flush();
		session::set_recording_flush(finish_recording);
	}
	system::set_sdl_hints();
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
	{
		host::log("SDL_Init: %s", SDL_GetError());
		return false;
	}
	g_sdl_video = true;
	return true;
}

void shutdown()
{
	if (g_recording)
	{
		g_recording->writer.reset();
		if (g_recording->packed != nullptr)
			gzclose(g_recording->packed);
		else
			std::fclose(g_recording->plain);
		g_recording.reset();
	}
}

void take_down()
{
	if (g_texture != nullptr)
		SDL_DestroyTexture(g_texture);
	if (g_renderer != nullptr)
		SDL_DestroyRenderer(g_renderer);
	if (g_window != nullptr)
		SDL_DestroyWindow(g_window);
	g_texture = nullptr;
	g_renderer = nullptr;
	g_window = nullptr;
	if (g_sdl_video)
		SDL_QuitSubSystem(SDL_INIT_VIDEO); // the sound goes on until the game closes it
	g_sdl_video = false;
}

std::optional<std::int64_t> replay_date()
{
	for (t_replay_action const& action : script_of_replay().actions)
	{
		if (action.kind == t_kind::date)
			return action.amount;
	}
	return std::nullopt;
}

bool has_event()
{
	if (g_events.empty())
	{
		host_events();

		std::uint32_t const now = host::clock_unread() - g_replay_start;

		if (g_replay)
			run_replay(*g_replay, now);
		if (g_recording)
			run_recording(*g_recording, now);
	}
	return !g_events.empty();
}

std::optional<std::uint32_t> next_action_time()
{
	if (!g_replay || g_replay->next >= g_replay->actions.size())
		return std::nullopt;
	return g_replay_start + g_replay->actions[g_replay->next].time;
}

void present()
{
	if (!g_dirty || g_texture == nullptr || host::current_task() != host::k_main_task)
		return;
	if (!g_replay)
	{
		std::uint64_t const now = SDL_GetTicksNS();

		if (now - g_last_present < k_present_interval)
			return;
		g_last_present = now;
	}
	g_dirty = false;
	if (!SDL_UpdateTexture(g_texture, nullptr, g_screen.data(), g_width * 2) || !SDL_RenderClear(g_renderer)
     || !SDL_RenderTexture(g_renderer, g_texture, nullptr, nullptr) || !SDL_RenderPresent(g_renderer))
		report("screen", "cannot be shown: %s", SDL_GetError());
}

void present_standing()
{
	if (g_dirty && !g_replay && SDL_GetTicksNS() - g_changed_at >= k_standing)
		present();
}

void save_screen_in_handler(char const* path)
{
	static u8 row[k_widest_screen * 3];
	u8        header[54];

	if (g_width == 0)
		return;

	i32 const descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (descriptor < 0)
		return;
	bmp_header(header);
	if (write(descriptor, header, sizeof(header)) == static_cast<ssize_t>(sizeof(header)))
	{
		for (i32 y = g_height - 1; y >= 0; --y)
		{
			bmp_row(y, row);
			if (write(descriptor, row, static_cast<std::size_t>(g_width * 3)) != static_cast<ssize_t>(g_width * 3))
				break;
		}
	}
	close(descriptor);
}
}

// --- platform/window.h ---------------------------------------------------------------------------------------------

bool platform::open_window(char const* title)
{
	window::g_title = title;
	return true;
}

void platform::close_window()
{
	if (window::g_window != nullptr)
		SDL_HideWindow(window::g_window);
}

bool platform::next_event(t_event& event)
{
	using namespace window;

	if (!has_event())
	{
		host::yield_to_tasks();
		return false;
	}
	event = g_events.front();
	g_events.pop_front();
	return true;
}

void platform::wait_for_event(uint32_t milliseconds)
{
	host::wait_for_event(milliseconds);
}

void platform::get_mouse_position(i32& x, i32& y)
{
	x = window::g_mouse_x;
	y = window::g_mouse_y;
}

bool platform::is_key_down(i32 key)
{
	return window::g_down[key];
}

// --- platform/screen.h ---------------------------------------------------------------------------------------------

// The window is made with the first screen. A replay never fills the host's screen.
void platform::open_screen(i32 width, i32 height, bool full_screen)
{
	using namespace window;

	bool const fills = full_screen && !g_replay && system::k_window.game_may_fill_screen;

	if (g_window == nullptr)
	{
		SDL_WindowFlags const flags = SDL_WINDOW_RESIZABLE | system::k_window.flags | (fills ? SDL_WINDOW_FULLSCREEN : 0);

		if (!SDL_CreateWindowAndRenderer(g_title.c_str(), width, height, flags, &g_window, &g_renderer))
		{
			report("window", "SDL_CreateWindowAndRenderer: %s", SDL_GetError());
			return;
		}
		// The driver may have registered its own shutdown while creating the renderer.
		// Release the window before it runs, even on systems without a linker wrapper for exit.
		std::atexit(take_down);
		host::log("window %dx%d%s, renderer %s", width, height, fills ? " on the full screen" : "",
            SDL_GetRendererName(g_renderer));
		// The window comes to the front, as Windows tells a program whose window is shown.
		activate(true);
	}
	else
	{
		if (!SDL_SetWindowFullscreen(g_window, fills))
			report("full screen", "%s: %s", fills ? "on" : "off", SDL_GetError());
		if (!fills && (width != g_width || height != g_height))
			SDL_SetWindowSize(g_window, width, height);
	}
	// A game on the full screen keeps the pointer on it, as DirectDraw's exclusive mode did; SDL lets it go while
	// the window is not in front.
	SDL_SetWindowMouseGrab(g_window, fills);
	if (width != g_width || height != g_height)
	{
		if (g_texture != nullptr)
			SDL_DestroyTexture(g_texture);
		g_width = width;
		g_height = height;
		SDL_SetRenderLogicalPresentation(g_renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
		g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, width, height);
		if (g_texture == nullptr)
		{
			report("window", "SDL_CreateTexture: %s", SDL_GetError());
			return;
		}
		SDL_SetTextureScaleMode(g_texture, system::k_window.scaling);
		g_mouse_x = std::min(g_mouse_x, width - 1);
		g_mouse_y = std::min(g_mouse_y, height - 1);
	}
	g_screen.assign(static_cast<std::size_t>(width * height), 0);
	g_dirty = true;
	g_changed_at = SDL_GetTicksNS();
}

void platform::copy_to_screen(i32 x, i32 y, i32 width, i32 height, uint16_t const* pixels, i32 pitch)
{
	using namespace window;

	present_standing();
	for (i32 row = 0; row < height; ++row)
	{
		std::memcpy(&g_screen[static_cast<std::size_t>((y + row) * g_width + x)],
              reinterpret_cast<char const*>(pixels) + row * pitch, static_cast<std::size_t>(width) * 2);
	}
	if (!g_dirty)
		g_changed_at = SDL_GetTicksNS();
	g_dirty = true;
}
