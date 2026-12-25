// The window of a thieves' guild: a bar for each player shows how many towns it has, how strong its armies and garrisons are, by
// the experience that they are worth to an enemy, and its income.
//
// Evidence: the constructor (0x00887b40) and the destructor have the members; the debug map has the names of the functions.
#ifndef THIEVES_GUILD_WINDOW_H
#define THIEVES_GUILD_WINDOW_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "player_color.h"
#include "screen_point.h"
#include "window.h"
#include "window_rect.h"

class t_adventure_frame;
class t_adventure_map;
class t_button;

class t_thieves_guild_window : public t_window, public t_adventure_frame_listener
{
public:
	t_thieves_guild_window(t_adventure_frame* frame, t_adventure_map& map);

	virtual void close_dialog();
	virtual void on_armies_changed(); // the armies have changed
	virtual void on_towns_changed();  // the towns have changed

protected:
	void draw_bar(t_window* parent, t_screen_point point, int value, int maximum, t_player_color color, t_window_list& bars);
	void ok_clicked(t_button* button);
	void show_army_bars(t_adventure_map& map);
	void show_income_bars(t_adventure_map& map);
	void show_town_bars(t_adventure_map& map);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_window_list                m_army_bars;
	t_window_list                m_income_bars;
	t_window_list                m_town_bars;
};

#endif
