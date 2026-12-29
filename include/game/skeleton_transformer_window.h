// The window of the skeleton transformer of a town, which makes the undead out of other creatures.
//
// Evidence: the constructor (0x0084bab0) and the destructor have the members; the debug map has
// the names of the functions.
#ifndef SKELETON_TRANSFORMER_WINDOW_H
#define SKELETON_TRANSFORMER_WINDOW_H

#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "text_window.h"
#include "toggle_button.h"
#include "window.h"

class t_army;
class t_button;
class t_creature_array;
class t_town;
class t_town_window;

// What the window shows of one creature.
//
// Evidence: the names of the members are ours.
struct t_transformer_window_item
{
	t_counted_ptr<t_toggle_button>       button; // that selects the creature
	t_counted_ptr<t_bitmap_layer_window> portrait;
	t_counted_ptr<t_bitmap_layer_window> inset;
	t_counted_ptr<t_text_window>         number;
}; // SIZE(t_transformer_window_item, 0x10)

class t_skeleton_transformer_window : public t_window, public t_adventure_frame_listener
{
public:
	// The army may be NULL.
	t_skeleton_transformer_window(t_town_window* parent, t_town* town, t_army* army);

	virtual void close_dialog();

protected:
	void close_click(t_button* button);
	void do_transform(t_creature_array* army, int index, std::vector<t_transformer_window_item>& items);
	void max_click(t_button* button);
	void transform_click(t_button* button);

	t_creature_array*                      m_army;
	std::vector<t_transformer_window_item> m_army_items;
	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	t_creature_array*                      m_garrison;
	std::vector<t_transformer_window_item> m_garrison_items;
	int                                    m_unknown_fc;  // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_window>                m_unknown_100; // Dead in retail (never used): neither the debug build nor Complete names it
	t_button*                              m_transform_button;
}; // SIZE(t_skeleton_transformer_window, 0x108)

#endif
