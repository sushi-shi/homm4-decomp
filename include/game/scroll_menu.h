// A menu that rolls down like a scroll. A click beside it closes it.
#ifndef SCROLL_MENU_H
#define SCROLL_MENU_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "window.h"

#include <string>
#include <vector>

class t_bitmap_layer;
class t_bitmap_layer_window;
class t_button;
class t_idle_processor;

class t_scroll_menu : public t_window
{
public:
	t_scroll_menu(t_window* parent);
	~t_scroll_menu();

	void         add_item(std::string const& text, t_handler handler, std::string const& help_text = "");
	void         animate();
	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	// The point is that of the upper right corner.
	void         open(t_screen_point point);

protected:
	void button_click(t_button* button, t_handler handler);

	std::vector<t_bitmap_layer const*>   m_frames; // the roll at the lower end, which grows thinner
	t_bitmap_layer const*                m_background;
	t_screen_rect                        m_text_rect; // of the first item
	int                                  m_height;    // when it is open
	int                                  m_frame;
	t_counted_ptr<t_bitmap_layer_window> m_top_bar;
	t_counted_ptr<t_window>              m_item_window; // the parent of the items, which shows a part of them
	t_counted_ptr<t_window>              m_unknown_f8;  // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_bitmap_layer_window> m_roll;
	t_counted_ptr<t_window>              m_mouse_item; // the one under the mouse
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_idle_processor*                    m_animator;
	t_screen_point                       m_position; // of the next item
	bool                                 m_is_passing_event; // to an item, which must not send it back
}; // SIZE(t_scroll_menu, 0x11c)

#endif
