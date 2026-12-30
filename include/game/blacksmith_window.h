// Buying artifacts from the blacksmith of a town.
#ifndef BLACKSMITH_WINDOW_H
#define BLACKSMITH_WINDOW_H

#include "adventure_frame_listener.h"
#include "artifact.h"
#include "artifact_type.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "button.h"
#include "button_cache.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "window.h"

#include <string>

class t_external_string;
class t_adventure_frame;
class t_army;
class t_bitmap_layer_window;
class t_creature_array_window;
class t_creature_stack;
class t_player;
class t_text_window;
class t_town;

// An artifact that the blacksmith sells.
//
// Evidence: the constructor and the destructor have the pointers that nothing uses.
struct t_blacksmith_item_struct
{
	t_text_window*          m_cost_window;
	t_counted_ptr<t_window> m_unknown_4; // Dead in retail (never used): neither the debug build nor Complete names it
	t_button*               m_down_button;
	t_artifact              m_artifact;
	t_button*               m_button; // the picture of the artifact: it buys one more
	t_text_window*          m_count_window;
	t_counted_ptr<t_window> m_unknown_70; // Dead in retail (never used): neither the debug build nor Complete names it
	int                     m_count;
	t_counted_ptr<t_window> m_unknown_78; // Dead in retail (never used): neither the debug build nor Complete names it
	int                     m_unknown_7c; // Dead in retail (never used): neither the debug build nor Complete names it
	bool                    m_is_used;
	t_button*               m_up_button;
}; // SIZE(t_blacksmith_item_struct, 0x88)

class t_blacksmith_window : public t_window, public t_adventure_frame_listener
{
public:
	enum
	{
		k_maximum_arms = 4,
		k_maximum_potions = 5
	};

	// Without an army only the garrison can buy.
	t_blacksmith_window(t_town const* town, t_army const* army, t_adventure_frame* frame, t_window* parent);

	virtual void close_dialog();
	virtual void on_materials_changed(); // the materials of the player have changed

protected:
	void              add_to_total_cost(int amount);
	void              buy_click(t_button* button);
	bool              check_buy_button_disable(); // true if the button is disabled
	void              close_click(t_button* button);
	void              create_creature_windows();
	void              create_item_display(t_artifact_type artifact, t_window* parent, t_blacksmith_item_struct* item);
	t_creature_stack* get_selected_creature();
	void              hero_select(t_creature_array_window* window, int slot);
	void              item_clicked_down(t_button* button, t_blacksmith_item_struct* item);
	void              item_clicked_up(t_button* button, t_blacksmith_item_struct* item);
	void              show_current_creature();
	void              subtract_from_total_cost(int amount);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_town_bitmaps;
	t_town const*                m_town;
	t_blacksmith_item_struct     m_arms[k_maximum_arms];
	t_blacksmith_item_struct     m_potions[k_maximum_potions];
	t_army const*                m_army;
	t_creature_array_window*     m_garrison_window;
	t_creature_array_window*     m_army_window;
	t_creature_array_window*     m_selected_window;
	t_bitmap_layer_window*       m_portrait;
	t_player*                    m_player;
	int                          m_gold;
	int                          m_total_cost;
	t_text_window*               m_total_cost_window;
	t_text_window*               m_gold_window;
	t_button*                    m_buy_button;
}; // SIZE(t_blacksmith_window, 0x5d4)

// Pressing it presses the button of the item, too.
class t_blacksmith_button : public t_button
{
public:
	t_blacksmith_button(t_button* item_button, t_cached_ptr<t_button_bitmaps>& bitmaps, t_screen_point point,
	                    t_window* parent, std::string const& text);

	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);

protected:
	t_button* m_item_button;
}; // SIZE(t_blacksmith_button, 0x17c)

// The dialog of the blacksmith on the map uses them, too.
extern t_external_string const k_hotkey_buy;
extern t_button_cache          k_l_arrow;
extern t_button_cache          k_r_arrow;
extern t_bitmap_group_cache    k_center_box;
extern t_bitmap_group_cache    k_blacksmith_background_bitmaps;
extern t_bitmap_group_cache    k_blacksmith_picture_bitmaps[]; // the last one is not that of a town

// The images of the button are the layers whose names begin with the name.
t_button* create_blacksmith_button(std::string const& name, t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent);

#endif
