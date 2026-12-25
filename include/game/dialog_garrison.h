// The dialog in which an army and a garrison exchange creatures.
#ifndef DIALOG_GARRISON_H
#define DIALOG_GARRISON_H

#include "adventure_frame_listener.h"
#include "army.h"
#include "bitmap_group.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array_window.h"
#include "ownable_garrisonable_adv_object.h"
#include "window.h"

#include <string>

class t_adventure_frame;
class t_bitmap_group_cache;

class t_dialog_garrison : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_garrison(t_adventure_frame* frame);

	// The army may be 0.
	void init_dialog(t_army* army, t_ownable_garrisonable_adv_object* garrison, std::string const& title,
	                 std::string const& message);

	virtual void close_dialog();

protected:
	void cancel_divide_mode();
	void check_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid);
	void check_split(t_creature_array_window::t_split_min_max_data& data);
	void close_click(t_button* button);
	void create_garrison_window();
	void creature_double_click(t_creature_array_window* window, int slot);
	void move_down_clicked(t_button* button);
	void move_up_clicked(t_button* button);
	void split_clicked(t_button* button);

	t_cached_ptr<t_bitmap_group>                     m_bitmaps;
	t_counted_ptr<t_ownable_garrisonable_adv_object> m_garrison;
	t_counted_ptr<t_creature_array_window>           m_garrison_window;
	bool                                             m_army_is_new; // it takes the creatures that leave the garrison
	int                                              m_unknown_e0;  // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_button>                          m_split_button;
	t_counted_ptr<t_army>                            m_army;
	t_counted_ptr<t_creature_array_window>           m_army_window;
}; // SIZE(t_dialog_garrison, 0xf0)

extern t_bitmap_group_cache k_garrison_bitmaps;

#endif
