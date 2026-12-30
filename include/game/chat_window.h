// The chat between the players of a network game: the window, and the record of
// what they have said.
//
// Evidence: the names of the functions are those of homm4-symbols, except for the short ones
// that are copied into others.
#ifndef CHAT_WINDOW_H
#define CHAT_WINDOW_H

#include <algorithm>
#include <list>
#include <string>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "key_code.h"
#include "network_message_processor.h"
#include "text_edit_window.h"
#include "text_window.h"
#include "window.h"

class t_chat_window;

extern t_key_code g_chat_key; // opens and closes the window

// Lives as long as the game, so that a window which is opened later shows the older messages too.
class t_chat_processor : public t_network_message_processor, public t_counted_object
{
	typedef std::list<t_chat_window*> t_chat_window_list;

public:
	t_chat_processor();
	virtual ~t_chat_processor();

	void add_message(unsigned long player_id, bool is_whisper, std::string const& text);
	void add_window(t_chat_window* window)
	{
		if (std::find(m_windows.begin(), m_windows.end(), window) == m_windows.end())
			m_windows.push_back(window);
	}
	std::string const& get_text() const
	{
		return m_text;
	}
	virtual bool process_message(t_counted_ptr<t_network_message> message);
	void         remove_window(t_chat_window* window)
	{
		t_chat_window_list::iterator position = std::find(m_windows.begin(), m_windows.end(), window);

		if (position != m_windows.end())
			m_windows.erase(position);
	}

private:
	std::string        m_text; // one line for each message
	t_chat_window_list m_windows;
}; // SIZE(t_chat_processor, 0x28)

class t_chat_window : public t_window
{
public:
	t_chat_window(t_window* parent, t_counted_ptr<t_chat_processor> processor);
	virtual ~t_chat_window();

	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	virtual void on_close();
	void         update_text();

private:
	void          change_target_click(t_window* window);
	void          chat_input_finished(t_text_edit_window* window);
	void          drag(t_screen_point point);
	t_screen_rect get_layer_rect(std::string const& name) const;
	void          initialize();
	void          set_target(unsigned long player_id);

	t_counted_ptr<t_bitmap_layer_window> m_background;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_text_edit_window*                  m_input;
	t_text_window*                       m_output;
	t_counted_ptr<t_chat_processor>      m_processor;
	t_text_window*                       m_target_text;
	bool                                 m_dragging;
	t_screen_point                       m_drag_point; // where the mouse was, on the screen
	unsigned long                        m_target;     // the player who gets the messages, or k_all_network_players
}; // SIZE(t_chat_window, 0xf0)

#endif
