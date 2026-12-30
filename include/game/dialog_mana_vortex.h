// The dialog of a mana vortex, which gives a hero of the player's choice twice
// the usual spell points.
#ifndef DIALOG_MANA_VORTEX_H
#define DIALOG_MANA_VORTEX_H

#include <string>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_adventure_frame;
class t_button;
class t_creature_array;
class t_creature_array_window;
class t_text_window;

class t_dialog_mana_vortex : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_mana_vortex(t_window* parent, t_adventure_frame* frame);

	// The second army can be NULL.
	// Without a result type in the original too, so that it returns int.
	init_dialog(t_creature_array* army, t_creature_array* second_army, std::string const& title,
	            std::string const& text, std::string const& result_text);

	virtual void close_dialog();

protected:
	void cancel_click(t_button* button);
	void close_click(t_button* button);
	void hero_selection_change(t_creature_array_window* window, int slot);

	std::string                  m_result_text;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_text_window*               m_gain_window;
	std::string                  m_text;
	t_creature_array_window*     m_army_window;
	int                          m_unknown_fc;         // Dead in retail (never used): neither the debug build nor Complete names it
	t_creature_array_window*     m_second_army_window; // nothing sets it if there is no second army
}; // SIZE(t_dialog_mana_vortex, 0x104)

#endif
