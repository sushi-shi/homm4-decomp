// Asks whether to keep the gold of a treasure chest or to give it away for experience.
//
// Evidence: the debug map has the names of the functions.
#ifndef TREASURE_CHEST_WINDOW_H
#define TREASURE_CHEST_WINDOW_H

#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_adv_treasure_chest;
class t_button;
class t_toggle_button;

class t_treasure_chest_window : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_gold,
		k_result_experience
	};

	t_treasure_chest_window(t_window* parent, t_adv_treasure_chest* chest);

protected:
	void close_click(t_button* button);
	void create_buttons(t_screen_point origin);
	void create_labels(t_screen_point origin);
	void exp_change(t_button* button);
	void gold_change(t_button* button);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_toggle_button*             m_experience_button;
	t_toggle_button*             m_gold_button;
	t_window*                    m_background; // covers the image behind the dialog
	t_button_group               m_buttons;
	t_adv_treasure_chest*        m_chest;
}; // SIZE(t_treasure_chest_window, 0xec)

#endif
