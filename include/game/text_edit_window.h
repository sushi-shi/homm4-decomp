// A text that the user can change, with a caret.
#ifndef TEXT_EDIT_WINDOW_H
#define TEXT_EDIT_WINDOW_H

#include "text_window.h"

class t_text_edit_window : public t_text_window
{
public:
	t_text_edit_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
	                   t_pixel_24 const& color);

	virtual void begin_edit();
	void         enable(bool enabled);
	virtual bool key_down(t_key_event event);
	virtual bool key_press(char character);
	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void on_keyboard_focus_lost();
	virtual void on_size_change(t_screen_rect const& rect);
	// Called after each change by the user.
	void set_change_handler(t_handler_1<t_text_edit_window*> handler);
	// Called when the user presses the enter key.
	void set_end_edit_handler(t_handler_1<t_text_edit_window*> handler);

protected:
	void         build_caret_window();
	void         delete_char();
	virtual void on_text_change();
	void         position_caret();

	int                              m_unknown_120; // Dead in retail (never read): always 0; neither the debug build nor Complete names it
	int                              m_caret_row;
	int                              m_caret_position; // in the whole text
	t_window*                        m_caret_window;
	t_handler_1<t_text_edit_window*> m_change_handler;
	t_pixel_24                       m_caret_color;
	bool                             m_is_editing;
	bool                             m_is_enabled;
	t_handler_1<t_text_edit_window*> m_end_edit_handler;
	int                              m_max_rows; // that fit into the window
}; // SIZE(t_text_edit_window, 0x144)

inline void t_text_edit_window::enable(bool enabled)
{
	m_is_enabled = enabled;
	if (m_is_editing && !enabled)
		on_keyboard_focus_lost();
}

inline void t_text_edit_window::set_change_handler(t_handler_1<t_text_edit_window*> handler)
{
	m_change_handler = handler;
}

inline void t_text_edit_window::set_end_edit_handler(t_handler_1<t_text_edit_window*> handler)
{
	m_end_edit_handler = handler;
}

#endif
