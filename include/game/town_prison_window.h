// The heroes that sit in the prison of a town.
#ifndef TOWN_PRISON_WINDOW_H
#define TOWN_PRISON_WINDOW_H

#include "fixed_ints.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "town.h"
#include "window.h"

#include <vector>

class t_adventure_frame;
class t_bitmap_layer_window;
class t_button;
class t_external_string;
class t_scrollbar;
class t_text_window;

class t_town_prison_window : public t_window, public t_adventure_frame_listener
{
public:
	t_town_prison_window(t_town* town, t_adventure_frame* frame, t_window* parent);

	virtual void close_dialog();

private:
	void close_click(t_button* button);
	void create_frames(t_screen_point const& point, i32 count, t_window* parent);
	void portrait_clicked(t_button* button, i32 frame);
	void scrollbar_move(t_scrollbar* scrollbar, i32 position);
	void set_highlight(i32 frame);
	void update_frames(i32 first_prisoner);

	t_cached_ptr<t_bitmap_group>        m_bitmaps;
	i32                                 m_highlighted_frame;
	t_cached_ptr<t_bitmap_group>        m_banners;
	i32                                 m_first_prisoner; // the one in the first frame
	std::vector<t_bitmap_layer_window*> m_unknown_e4;     // Unused: the constructor shows it, nothing names it
	t_bitmap_layer_window*              m_hero_banner; // Never read: it never gets an image
	t_text_window*                      m_hero_name;
	t_text_window*                      m_hero_class;
	t_text_window*                      m_hero_level;
	t_bitmap_layer_window*              m_hero_flag;
	t_bitmap_layer_window*              m_hero_portrait;
	std::vector<t_bitmap_layer_window*> m_rings;
	std::vector<t_window*>              m_flags; // for every prisoner
	std::vector<t_bitmap_layer_window*> m_highlights;
	std::vector<t_bitmap_layer_window*> m_portraits;
	i32                                 m_selected_prisoner;
	std::vector<t_town_prisoner>        m_prisoners;
	t_scrollbar*                        m_scrollbar;
	t_counted_ptr<t_town>               m_town;
};

extern t_external_string const k_text_class_level;

#endif
