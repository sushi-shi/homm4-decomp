#include "precompiled.h"

#include "chat_window.h"

#include "adventure_sounds.h"
#include "bitmap_group_cache.h"
#include "configuration.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_event.h"
#include "main_window.h"
#include "mouse_event.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_peer.h"
#include "replace_keywords.h"
#include "scroll_menu.h"
#include "scrollbar.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"

DATA_AT(0x00a5df8c)
t_key_code g_chat_key = k_key_f2;

namespace
{
	DATA_AT(0x00aa6360)
	t_bitmap_group_cache const k_bitmaps("dialog.multiplayer.chat");
	DATA_AT(0x00aa6348)
	t_external_string const k_text_everyone("multiplayer_chat_everyone");
	DATA_AT(0x00aa6330)
	t_external_string const k_text_send_to("multiplayer_chat_send_to");
	DATA_AT(0x00aa6318)
	t_external_string const k_text_whispering("multiplayer_chat_whispering");

	// A part of the background that can be clicked.
	class t_hidden_button : public t_window
	{
	public:
		t_hidden_button(t_screen_rect rect, t_window* parent);

		virtual bool is_contained(t_screen_point point) const;
		virtual void left_button_down(t_mouse_event const& event);
		virtual void left_button_up(t_mouse_event const& event);
		void         set_click_handler(t_handler_1<t_window*> handler);

	private:
		bool                   m_is_pressed;
		t_handler_1<t_window*> m_click_handler;
	}; // SIZE(t_hidden_button, 0xcc)

	// The key that opens the window closes it as well.
	class t_custom_edit_window : public t_text_edit_window
	{
	public:
		t_custom_edit_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent, t_pixel_24 color);

		virtual bool key_down(t_key_event event);
	}; // SIZE(t_custom_edit_window, 0x144)

	// The text window moves its scroll bar, but not the other way round.
	class t_custom_text_window : public t_text_window
	{
	public:
		t_custom_text_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
		                     t_pixel_24 const& color, bool scrolls_by_itself, bool start_at_bottom);

		virtual void set_scroll_position(int position);
	}; // SIZE(t_custom_text_window, 0x120)

	VA(0x005c9280, 0x7b)
	void t_hidden_button::set_click_handler(t_handler_1<t_window*> handler)
	{
		m_click_handler = handler;
	}

	t_hidden_button::t_hidden_button(t_screen_rect rect, t_window* parent)
		: t_window(k_transparent, parent)
	{
		init(rect);
		m_is_pressed = false;
	}

	VA(0x005c9380, 0x43)
	bool t_hidden_button::is_contained(t_screen_point point) const
	{
		return is_point_in_rect(point, get_client_rect());
	}

	VA(0x005c93d0, 0xe2)
	void t_hidden_button::left_button_down(t_mouse_event const& event)
	{
		if (!m_is_pressed)
		{
			m_is_pressed = true;
			get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
		}
	}

	VA(0x005c94c0, 0x2a)
	void t_hidden_button::left_button_up(t_mouse_event const& event)
	{
		if (m_is_pressed)
		{
			m_is_pressed = false;
			m_click_handler(this);
		}
	}

	t_custom_edit_window::t_custom_edit_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent,
	                                           t_pixel_24 color)
		: t_text_edit_window(font, rect, parent, "", color)
	{
	}

	VA(0x005c97d0, 0xb4)
	bool t_custom_edit_window::key_down(t_key_event event)
	{
		if (event.check_key_event(g_chat_key) && m_is_editing)
		{
			get_parent()->get_parent()->key_down(event);
			return true;
		}
		return t_text_edit_window::key_down(event);
	}

	t_custom_text_window::t_custom_text_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent,
	                                           std::string const& text, t_pixel_24 const& color, bool scrolls_by_itself,
	                                           bool start_at_bottom)
		: t_text_window(font, rect, parent, text, color, scrolls_by_itself, start_at_bottom)
	{
	}

	VA(0x005c99f0, 0x17)
	void t_custom_text_window::set_scroll_position(int position)
	{
		if (m_scrollbar != NULL)
			m_scrollbar->set_position(position);
	}
}

VA(0x005c9a10, 0x107)
t_chat_window::t_chat_window(t_window* parent, t_counted_ptr<t_chat_processor> processor)
	: t_window(k_invisible, parent), m_processor(processor), m_dragging(false), m_target(k_all_network_players)
{
	m_processor->add_window(this);
	initialize();
}

VA(0x005c9b40, 0x10c)
t_chat_window::~t_chat_window()
{
	m_processor->remove_window(this);
}

// The picture has a place for a button that closes the window too, but the game makes none: only
// the key closes it.
//
// Retail bug: the place from the configuration is not compared with the screen. After a change to a
// smaller resolution the window can open below the edge, and drag() does not move a window that is
// not wholly inside.
// Chosen for the match, not proven: the last of the four rectangles of get_layer_rect is written
// with brackets and not with "=". That one of the four is, or that something else here costs 4
// tuples more, is shown by both compilers.
VA(0x005c9c50, 0xa5f)
void t_chat_window::initialize()
{
	t_help_block const& help = get_help_block("multiplayer_chat");
	t_screen_rect       rect;
	t_screen_rect       limits;

	limits = get_parent()->get_client_rect();
	m_bitmaps = k_bitmaps.get();
	rect = m_bitmaps->get_rect();

	int x = 0;
	int y = 0;

	if (get_config_value("chat_window_x", x) && get_config_value("chat_window_y", y))
		rect += t_screen_point(x, y);
	else
		rect += t_screen_point((limits.width() - rect.width()) / 2, limits.height() - rect.height() - 10);
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);

	t_pixel_24    color(0, 0, 0);
	t_screen_rect output_rect = get_layer_rect("output");

	m_output = new t_custom_text_window(get_font(16), output_rect, this, m_processor->get_text(), color, false, false);
	m_output->set_scroll_position(m_output->get_scroll_range());
	set_help(m_output, help, "chat_out");

	t_screen_rect input_rect = get_layer_rect("input");

	m_input = new t_custom_edit_window(get_font(14), input_rect, this, color);
	set_help(m_input, help, "chat_in");

	t_handler_1<t_text_edit_window*> handler;

	handler = bound_handler(*this, &t_chat_window::chat_input_finished);
	m_input->set_end_edit_handler(handler);
	m_input->begin_edit();

	t_screen_rect target_rect(get_layer_rect("target"));

	m_target_text = new t_text_window(get_font(target_rect.height() - 2), target_rect, this, "", color);
	set_help(m_target_text, help, "chat_target");
	set_target(k_all_network_players);

	t_screen_rect    button_rect = get_layer_rect("change_target");
	t_hidden_button* button = new t_hidden_button(button_rect, this);

	button->set_click_handler(bound_handler(*this, &t_chat_window::change_target_click));
	set_help(button, help, "chat_target");
	init(rect);
}

VA(0x005ca8a0, 0x2fa)
void t_chat_window::chat_input_finished(t_text_edit_window* window)
{
	std::string text = window->get_text();

	if (text.empty())
	{
		window->begin_edit();
		return;
	}

	bool is_whisper = m_target != k_all_network_players;

	m_processor->add_message(get_network_manager()->get_local_player_id(), is_whisper, text);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_chat);

	write_string16(*message, text);
	put(*message, is_whisper);
	get_network_manager()->send(m_target, message, true);
	window->set_text("");
	window->begin_edit();
}

VA(0x005cacd0, 0x2c8)
void t_chat_window::change_target_click(t_window* window)
{
	t_network_peer* peer = get_network_manager()->get_peer();

	if (peer != NULL)
	{
		peer->lock(true);

		t_network_peer::t_player_map const& players = peer->get_players();
		t_scroll_menu*                      menu = new t_scroll_menu(get_parent());

		menu->add_item(k_text_everyone, add_argument(bound_handler(*this, &t_chat_window::set_target), k_all_network_players));

		t_network_peer::t_player_map::const_iterator player;
		t_network_peer::t_player_map::const_iterator end;

		player = players.begin();
		end = players.end();

		while (player != end)
		{
			t_network_player_info const& info = (*player).second;

			if (!info.is_local)
				menu->add_item(info.name,
				               add_argument(bound_handler(*this, &t_chat_window::set_target), (*player).first));
			++player;
		}

		t_screen_point position;

		position = window->get_screen_rect().top_left();
		position = get_parent()->to_client(position);
		menu->open(position);
		menu->move_to_front();
		peer->lock(false);
	}
}

VA(0x005cafa0, 0x244)
void t_chat_window::set_target(unsigned long player_id)
{
	m_target = player_id;

	std::string name;

	if (m_target == k_all_network_players)
		name = k_text_everyone;
	else if (!get_network_manager()->get_player_name(m_target, name))
	{
		name = k_text_everyone;
		m_target = k_all_network_players;
	}
	m_target_text->set_text(replace_keywords(k_text_send_to, "%target%", name));
}

// Evidence: the Mac version has it at this place (0x612c10).
void t_chat_window::drag(t_screen_point point)
{
	t_screen_point offset = point - m_drag_point;
	t_screen_rect  rect = get_parent()->to_client(get_screen_rect());
	t_screen_rect  limits = get_parent()->get_client_rect();

	m_drag_point = point;
	rect += offset;
	if (limits.contains(rect))
		move(rect);
}

VA(0x005cb1f0, 0x2d)
void t_chat_window::left_button_down(t_mouse_event const& event)
{
	if (capture_mouse())
	{
		m_dragging = true;
		m_drag_point = event.screen_point;
	}
}

VA(0x005cb220, 0x132)
void t_chat_window::left_button_up(t_mouse_event const& event)
{
	if (m_dragging)
	{
		drag(event.screen_point);
		release_mouse();
		m_dragging = false;
	}
}

VA(0x005cb360, 0x202)
void t_chat_window::mouse_move(t_mouse_event const& event)
{
	if (!m_dragging)
		return;
	if (!event.left_button)
	{
		drag(event.screen_point);
		release_mouse();
		m_dragging = false;
	}
	else if (get_mouse_position(this) == event.point)
		drag(event.screen_point);
}

VA(0x005cb5b0, 0x5a)
void t_chat_window::on_close()
{
	t_screen_rect rect = get_parent()->to_client(get_screen_rect());

	set_config_value("chat_window_x", rect.left);
	set_config_value("chat_window_y", rect.top);
}

VA(0x005cb610, 0x101)
t_screen_rect t_chat_window::get_layer_rect(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect();
}

void t_chat_window::update_text()
{
	m_output->set_start_at_bottom(true);
	m_output->set_text(m_processor->get_text());
	m_output->set_scroll_position(m_output->get_scroll_range());
}

VA(0x005cb720, 0xd0)
t_chat_processor::t_chat_processor()
{
	get_network_manager()->add_message_processor(this);
}

VA(0x005cb820, 0x10c)
t_chat_processor::~t_chat_processor()
{
	get_network_manager()->remove_message_processor(this);
}

VA(0x005cb930, 0x2d5)
void t_chat_processor::add_message(unsigned long player_id, bool is_whisper, std::string const& text)
{
	std::string name;

	if (get_network_manager()->get_player_name(player_id, name))
	{
		std::string line; // Dead in retail (never used): the game constructs it

		if (is_whisper)
			m_text += format_string("%s %s : %s\n", name.c_str(), k_text_whispering.c_str(),
			                        text.c_str());
		else
			m_text += format_string("%s : %s\n", name.c_str(), text.c_str());

		t_chat_window_list::iterator window = m_windows.begin();
		t_chat_window_list::iterator end = m_windows.end();

		if (window == end)
			get_dialog_sound(k_dialog_sound_cyclops_melee)->play(get_sound_volume());
		else
		{
			while (window != end)
			{
				t_counted_ptr<t_chat_window> chat_window = *window++;

				chat_window->update_text();
			}
		}
	}
}

// Retail bug: a line from the setup has no flag. If one arrives when the game of the host has just
// begun, the read throws, and nothing catches it.
VA(0x005cbc10, 0x18e)
bool t_chat_processor::process_message(t_counted_ptr<t_network_message> message)
{
	t_network_message_type type = get<t_network_message_type>(*message);

	if (type == k_message_chat)
	{
		std::string text;

		read_string16(*message, text);

		bool is_whisper = false;

		*message >> is_whisper;

		add_message(message->get_sender_id(), is_whisper, text);
		return true;
	}
	return false;
}
