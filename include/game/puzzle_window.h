// Shows the pieces of the map that the obelisks have given to a player.
//
// Evidence: the constructor describes every member; the debug map has the names of the functions.
#ifndef PUZZLE_WINDOW_H
#define PUZZLE_WINDOW_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "obelisk_color.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_adventure_treasure_map;
class t_blended_bitmap_window;
class t_button;
class t_idle_processor;
class t_player;
class t_text_window;

// Instead of a t_obelisk_color: the window shows no picture until the player clicks on a color. The
// name is ours.
int const k_no_obelisk_color = -1;

class t_puzzle_window : public t_window, public t_adventure_frame_listener
{
public:
	t_puzzle_window(t_window* parent, t_adventure_frame* frame, t_player* player, int color);
	virtual ~t_puzzle_window();

	virtual void close_dialog();
	void         on_idle(); // lets the pieces fade away when the player has found all of them

protected:
	void close_click(t_button* button);
	void display_artifact_location();
	void obelisk_clicked(t_button* button, t_obelisk_color color); // NULL from the constructor, for its color
	void reveal_picture(int count, int* order);                    // the order is not used

	t_cached_ptr<t_bitmap_group>          m_bitmaps;
	int                                   m_alpha; // of the pieces on the map; 0 if they do not fade
	t_idle_processor*                     m_fader;
	t_adventure_map*                      m_map;
	t_cached_ptr<t_bitmap_group>          m_piece_bitmaps;
	std::vector<t_counted_ptr<t_window> > m_pieces;
	std::vector<t_blended_bitmap_window*> m_fading_pieces;
	t_player*                             m_player;
	int                                   m_selected_color; // or k_no_obelisk_color
	t_adventure_treasure_map*             m_treasure_map; // NULL until the place of the artifact is known
	t_text_window*                        m_text_window;
}; // SIZE(t_puzzle_window, 0x118)

#endif
