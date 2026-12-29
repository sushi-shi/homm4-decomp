// The base of everything that the game shows on the screen and that takes input.
// Windows form a tree.
#ifndef WINDOW_H
#define WINDOW_H

#include "clip_list.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "uncopyable.h"
#include "window_clip_list.h"

#include <list>
#include <string>

class t_drag_object;
class t_mouse_window;
class t_paint_surface;
class t_window;
struct t_key_event;
struct t_mouse_event;

int const k_drop_shadow_distance = 5; // of a drop shadow from its window, to the right and down

class t_window : public t_counted_object, private t_uncopyable
{
public:
	enum t_transparency
	{
		k_opaque,
		k_transparent, // shows what lies behind it in places
		k_invisible    // paints nothing itself, only its children do
	};

	t_window(t_screen_rect const& rect, t_transparency transparency, t_window* parent);
	virtual ~t_window();

	// Evidence: the original has the functions in alphabetical order, as the order
	// of the virtual ones shows.
	static void                           begin_drag(t_drag_object* object);
	static void                           cancel_drag();
	bool                                  accept_drag(t_mouse_event const& event);
	bool                                  capture_mouse();
	void                                  close(bool for_children = true);
	static void                           close_help_balloon();
	static void                           close_system();
	virtual void                          drag_event(t_mouse_event const& event);
	void                                  fit_to_parent_rect();
	virtual t_window*                     get_child(t_screen_point point, bool even_if_hidden);
	t_window_list::iterator               get_children_begin();
	t_window_list::iterator               get_children_end();
	t_window_list::const_reverse_iterator get_children_rbegin() const;
	t_window_list::const_reverse_iterator get_children_rend() const;
	t_screen_rect                         get_client_rect() const;
	t_mouse_window*                       get_cursor(bool even_if_dragging) const;
	static t_drag_object*                 get_drag_object();
	int                                   get_height() const;
	std::string                           get_help_balloon_text() const;
	virtual std::string                   get_help_text(t_screen_point point) const;
	static t_window*                      get_keyboard_focus();
	static t_window*                      get_main_window();
	static t_window*                      get_modal_window();
	static t_window*                      get_mouse_window(t_screen_point point);
	t_window*                             get_parent() const;
	std::string                           get_right_click_text() const;
	t_screen_rect const&                  get_screen_rect() const;
	t_transparency                        get_transparency() const;
	int                                   get_width() const;
	static t_window*                      get_window(t_screen_point point);
	void                                  invalidate();
	void                                  invalidate(t_screen_rect const& rect);
	void                                  invalidate(t_clip_list const& list);
	static void                           invalidate_main_window(t_screen_rect const& rect);
	bool                                  is_child(t_window const* window) const;
	virtual bool                          is_contained(t_screen_point point) const;
	bool                                  is_open() const;
	bool                                  is_visible() const;
	virtual bool                          key_down(t_key_event event);
	virtual bool                          key_press(char character);
	virtual bool                          key_up(t_key_event event);
	virtual void                          left_button_down(t_mouse_event const& event);
	virtual void                          left_button_up(t_mouse_event const& event);
	virtual void                          left_double_click(t_mouse_event const& event);
	virtual bool                          menu_click(int item);
	virtual void                          mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
	virtual void                          mouse_move(t_mouse_event const& event);
	void                                  move(t_screen_point point);
	void                                  move(t_screen_rect const& rect, bool move_children = true);
	void                                  move_before(t_window* window);
	void                                  move_before(t_window_list::iterator position);
	void                                  move_screen_rect(t_screen_rect const& rect, bool move_children);
	void                                  move_to_back();
	void                                  move_to_front();
	virtual void                          on_close();
	virtual void                          on_keyboard_focus_lost();
	virtual void                          on_size_change(t_screen_rect const& rect);
	void                                  open(t_screen_rect const& rect, t_window* parent);
	static void                           open_help_balloon(t_screen_point point);
	virtual void                          paint(t_paint_surface& surface);
	void                                  paint_transparency(t_paint_surface& surface, t_window_list& windows);
	static void                           paint_windows(t_screen_rect& rect);
	static bool                           painting_needed();
	void                                  release_keyboard_focus();
	void                                  release_mouse();
	virtual void                          right_button_down(t_mouse_event const& event);
	virtual void                          right_button_up(t_mouse_event const& event);
	virtual void                          right_double_click(t_mouse_event const& event);
	int                                   run_modal(bool keep_handlers = false);
	void                                  set_cursor(t_mouse_window* cursor, bool for_children = true);
	void                                  set_drop_shadow(bool enabled);
	void                                  set_help_balloon_text(std::string const& text);
	void                                  set_keyboard_focus();
	void                                  set_right_click_text(std::string const& text);
	void                                  set_size_from_children();
	void                                  set_visible(bool visible);
	t_screen_point                        to_client(t_screen_point const& point) const;
	t_screen_rect                         to_client(t_screen_rect const& rect) const;
	t_screen_point                        to_parent(t_screen_point const& point) const;
	t_screen_rect                         to_parent(t_screen_rect const& rect) const;
	t_screen_point                        to_screen(t_screen_point const& point) const;
	t_screen_rect                         to_screen(t_screen_rect const& rect) const;
	virtual void                          update_size();
	virtual void                          update_transparency();

protected:
	t_window(t_transparency transparency, t_window* parent);

	virtual bool accept_drag(t_drag_object* object, t_mouse_event const& event);
	virtual void add_child(t_window* child);
	void         init(t_screen_rect const& rect);
	virtual void on_visibility_change();

private:
	void          clear_obscured_regions();
	void          close_children();
	void          close_window();
	t_screen_rect get_clipped_rect() const;
	void          get_visible_regions(t_clip_list& list, t_window_clip_list& windows, t_screen_rect const& rect) const;
	void          invalidate_screen_region(t_clip_list const& list, bool for_parent);
	void          paint_changes(t_screen_rect& rect);
	void          remove_child(t_window* child);
	void          remove_from_drawing();
	void          remove_regions(t_clip_list& list, t_screen_rect const& rect) const;
	void          set_child_cursor(t_mouse_window* cursor);
	void          set_visible_regions(t_clip_list& list, t_window_clip_list& windows, t_screen_rect const& rect);

protected:
	t_transparency m_transparency;
	int            m_modal_result; // what run_modal returns

private:
	t_clip_list                   m_invalid_region;
	t_window_list                 m_children;
	t_counted_ptr<t_mouse_window> m_cursor;
	t_counted_ptr<t_window>       m_drop_shadow;
	std::string                   m_help_balloon_text;
	bool                          m_is_invalid;
	t_window_list::iterator       m_position; // among the children of the parent
	bool                          m_has_mouse;
	bool                          m_is_open;
	t_window_clip_list            m_transparent_regions;

protected:
	t_window*                     m_parent; // the dialog for the score of a campaign reads it

private:
	std::string                   m_right_click_text;
	t_screen_rect                 m_screen_rect;
	bool                          m_is_visible;
	t_clip_list                   m_visible_regions;
}; // SIZE(t_window, 0xc4)

inline t_window_list::iterator t_window::get_children_begin()
{
	return m_children.begin();
}

inline t_window_list::iterator t_window::get_children_end()
{
	return m_children.end();
}

inline t_window_list::const_reverse_iterator t_window::get_children_rbegin() const
{
	return m_children.rbegin();
}

inline t_window_list::const_reverse_iterator t_window::get_children_rend() const
{
	return m_children.rend();
}

inline t_window* t_window::get_parent() const
{
	return m_parent;
}

inline int t_window::get_height() const
{
	return m_screen_rect.height();
}

inline std::string t_window::get_help_balloon_text() const
{
	return m_help_balloon_text;
}

inline t_screen_rect t_window::get_client_rect() const
{
	return t_screen_rect(0, 0, m_screen_rect.width(), m_screen_rect.height());
}

inline std::string t_window::get_right_click_text() const
{
	return m_right_click_text;
}

inline t_screen_rect const& t_window::get_screen_rect() const
{
	return m_screen_rect;
}

inline t_window::t_transparency t_window::get_transparency() const
{
	return m_transparency;
}

inline int t_window::get_width() const
{
	return m_screen_rect.width();
}

inline t_window* t_window::get_window(t_screen_point point)
{
	t_window* window = get_main_window();

	return window->get_child(window->to_client(point), false);
}

inline bool t_window::is_open() const
{
	return m_is_open;
}

inline bool t_window::is_visible() const
{
	return m_is_visible;
}

inline void t_window::set_help_balloon_text(std::string const& text)
{
	m_help_balloon_text = text;
}

inline void t_window::set_right_click_text(std::string const& text)
{
	m_right_click_text = text;
}

inline t_screen_point t_window::to_client(t_screen_point const& point) const
{
	return point - m_screen_rect.top_left();
}

inline t_screen_rect t_window::to_client(t_screen_rect const& rect) const
{
	return rect - m_screen_rect.top_left();
}

inline t_screen_point t_window::to_parent(t_screen_point const& point) const
{
	if (m_parent != NULL)
		return m_parent->to_client(point);
	return point;
}

inline t_screen_rect t_window::to_parent(t_screen_rect const& rect) const
{
	if (m_parent != NULL)
		return m_parent->to_client(rect);
	return rect;
}

inline t_screen_point t_window::to_screen(t_screen_point const& point) const
{
	return point + m_screen_rect.top_left();
}

inline t_screen_rect t_window::to_screen(t_screen_rect const& rect) const
{
	return rect + m_screen_rect.top_left();
}

#endif
