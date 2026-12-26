// A button with an image for each of its states.
#ifndef BUTTON_H
#define BUTTON_H

#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "key_event.h"
#include "pixel_24.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

#include <string>
#include <vector>

class t_bitmap_group;
class t_button_bitmaps;
class t_font;
class t_text_window;

class t_button : public t_window
{
public:
	t_button(t_cached_ptr<t_button_bitmaps>& bitmaps, t_screen_point point, t_window* parent, std::string const& text);
	t_button(t_screen_point point, t_window* parent);

	void add_hotkey(t_key_event const& hotkey);
	// If the image says where the text goes, the height of that place gives the font, and the one
	// of the caller changes.
	void add_text(std::string const& text, t_cached_ptr<t_font>& font, t_pixel_24 const& color,
	              t_pixel_24 const& highlighted_color, t_pixel_24 const& disabled_color, bool has_drop_shadow,
	              t_pixel_24 const& drop_shadow_color);
	void                   enable(bool enabled);
	virtual t_window*      get_child(t_screen_point point, bool even_if_hidden);
	t_handler_1<t_button*> get_click_handler() const;
	virtual bool           is_contained(t_screen_point point) const;
	bool                   is_enabled() const;
	bool                   is_pressed() const;
	virtual bool           key_down(t_key_event event);
	virtual bool           key_press(char character);
	virtual void           left_button_down(t_mouse_event const& event);
	virtual void           left_button_up(t_mouse_event const& event);
	virtual void           left_double_click(t_mouse_event const& event);
	virtual void           mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
	virtual void           mouse_move(t_mouse_event const& event);
	void                   reset_hotkeys();
	virtual void           right_button_up(t_mouse_event const& event);
	void                   set_click_handler(t_handler_1<t_button*> const& handler);
	void                   set_pressed_image(t_window* image);
	void                   set_double_click_handler(t_handler_1<t_button*> handler);
	void                   set_down_click_handler(t_handler_1<t_button*> const& handler);
	void                   set_highlighted(bool highlighted);
	void                   set_highlighted_image(t_window* image);
	void                   set_highlighted_pressed_image(t_window* image);
	void                   set_pressed(bool pressed);
	void                   set_disabled_image(t_window* image);
	void                   set_released_image(t_window* image);
	void                   set_right_click_handler(t_handler_1<t_button*> const& handler);
	void                   set_text(std::string const& text);
	virtual void           update_size();
	virtual void           update_transparency();

protected:
	t_screen_rect compute_size();
	void          set_image();

	t_cached_ptr<t_button_bitmaps> m_bitmaps;
	t_handler_1<t_button*>         m_click_handler;
	t_handler_1<t_button*>         m_down_click_handler;
	t_handler_1<t_button*>         m_double_click_handler;
	t_handler_1<t_button*>         m_right_click_handler;
	t_handler_1<t_button*>         m_leaving_handler;
	t_counted_ptr<t_window>        m_current_image;
	bool                           m_is_disabled;
	t_counted_ptr<t_window>        m_disabled_image;
	t_screen_rect                  m_disabled_rect; // where the text goes, in the image
	bool                           m_is_highlighted;
	t_counted_ptr<t_window>        m_highlighted_image;
	t_screen_rect                  m_highlighted_rect;
	t_counted_ptr<t_window>        m_highlighted_pressed_image;
	t_screen_rect                  m_highlighted_pressed_rect;
	std::vector<t_key_event>       m_hotkeys;
	bool                           m_is_pressed;
	t_counted_ptr<t_window>        m_pressed_image;
	t_screen_rect                  m_pressed_rect;
	t_counted_ptr<t_window>        m_released_image;
	t_screen_rect                  m_released_rect;
	t_text_window*                 m_disabled_text; // the texts are unset until add_text
	t_text_window*                 m_highlighted_text;
	t_text_window*                 m_highlighted_pressed_text;
	t_text_window*                 m_pressed_text;
	t_text_window*                 m_released_text;
}; // SIZE(t_button, 0x178)

inline void t_button::add_hotkey(t_key_event const& hotkey)
{
	m_hotkeys.push_back(hotkey);
}

inline void t_button::enable(bool enabled)
{
	if (m_is_disabled == enabled)
	{
		m_is_disabled = !enabled;
		set_image();
	}
}

inline t_handler_1<t_button*> t_button::get_click_handler() const
{
	return m_click_handler;
}

inline bool t_button::is_enabled() const
{
	return !m_is_disabled;
}

inline bool t_button::is_pressed() const
{
	return m_is_pressed;
}

inline void t_button::reset_hotkeys()
{
	m_hotkeys.clear();
}

inline void t_button::set_click_handler(t_handler_1<t_button*> const& handler)
{
	m_click_handler = handler;
}

inline void t_button::set_pressed_image(t_window* image)
{
	m_pressed_image = image;
	update_size();
	set_image();
}

inline void t_button::set_double_click_handler(t_handler_1<t_button*> handler)
{
	m_double_click_handler = handler;
}

inline void t_button::set_down_click_handler(t_handler_1<t_button*> const& handler)
{
	m_down_click_handler = handler;
}

inline void t_button::set_highlighted_image(t_window* image)
{
	m_highlighted_image = image;
	update_size();
	set_image();
}

inline void t_button::set_highlighted_pressed_image(t_window* image)
{
	m_highlighted_pressed_image = image;
	update_size();
	set_image();
}

inline void t_button::set_disabled_image(t_window* image)
{
	m_disabled_image = image;
	update_size();
	set_image();
}

inline void t_button::set_released_image(t_window* image)
{
	m_released_image = image;
	update_size();
	set_image();
}

inline void t_button::set_right_click_handler(t_handler_1<t_button*> const& handler)
{
	m_right_click_handler = handler;
}

// Makes a button from the layers name_released, name_pressed and so on of an image. Without the
// first there is no button.
t_button* create_button(t_cached_ptr<t_bitmap_group> group, std::string name, t_window* parent, t_screen_point point);
void      set_button_layers(t_button* button, t_cached_ptr<t_bitmap_group> group, std::string name);

#endif
