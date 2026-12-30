// The dialog after a battle: who has won, what both sides have lost, and a film of it.
#ifndef DIALOG_COMBAT_RESULTS_H
#define DIALOG_COMBAT_RESULTS_H

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "combat_result.h"
#include "combat_side.h"
#include "counted_ptr.h"
#include "creature_stack.h"

#include <string>

class t_button;
struct t_combat_escape_data;
class t_creature_array;
class t_text_window;

class t_combat_results_dialog : public t_bitmap_layer_window
{
public:
	// `defender` tells the side of the player who reads it. The armies, their losses and their
	// leaders are those of the attacker and then of the defender.
	t_combat_results_dialog(t_window* window, t_creature_array** armies, bool defender, t_creature_array* losses,
	                        t_combat_result result, bool in_town, t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
	                        t_combat_escape_data const& escape_data);

protected:
	// The name is that of the layer that gives the place of the text. `size` is the height of the
	// font or the number of rows that have to fit into the place.
	t_text_window* add_text(std::string const& text, std::string const& name, int size, bool is_font_height,
	                        bool center_vertical);
	t_text_window* add_text_creature_select(std::string const& text, std::string const& name, int size,
	                                        t_screen_point position, bool is_font_height);
	void           create_buttons();
	void           create_icons();
	void           create_text(t_combat_escape_data const& escape_data);
	void           initialize(t_combat_escape_data const& escape_data);
	void           ok_clicked(t_button* button);

	t_creature_array*               m_armies[k_combat_side_count];
	t_cached_ptr<t_bitmap_group>    m_creature_bitmaps; // only so they stay in memory
	t_cached_ptr<t_bitmap_group>    m_unused_bitmaps;   // Dead in retail (never used)
	t_cached_ptr<t_bitmap_group>    m_bitmaps;
	t_counted_ptr<t_creature_stack> m_leaders[k_combat_side_count];
	t_creature_array*               m_losses;
	t_window*                       m_window; // Dead in retail (never read)
	bool                            m_is_defender;
	t_combat_result                 m_result;
	t_text_window*                  m_title;
	bool                            m_in_town;
}; // SIZE(t_combat_results_dialog, 0x108)

#endif
