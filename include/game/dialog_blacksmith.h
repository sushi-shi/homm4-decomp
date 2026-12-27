// Buying artifacts from a blacksmith on the map.
#ifndef DIALOG_BLACKSMITH_H
#define DIALOG_BLACKSMITH_H

#include "fixed_ints.h"
#include "adventure_frame_listener.h"
#include "blacksmith_window.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

#include <string>

class t_adventure_frame;
class t_army;
class t_artifact;
class t_bitmap_layer_window;
class t_button;
class t_creature_array_window;
class t_creature_stack;
class t_player;
class t_text_window;

class t_dialog_blacksmith : public t_window, public t_adventure_frame_listener
{
public:
	enum
	{
		k_item_count = 4,
		k_potion_count = 5
	};

	t_dialog_blacksmith(t_adventure_frame* frame);

	// The second item is the special one; the items have the three others.
	// Without a result type in the original too, where it was int: it sets no result, and nothing reads one.
	void init_dialog(t_window* parent, t_army* army, t_artifact const* potions, t_artifact const* items,
	            t_artifact const* special_item, std::string const& title);

	virtual void close_dialog();
	virtual void on_materials_changed();

protected:
	void              add_to_total_cost(i32 amount);
	void              buy_click(t_button* button);
	bool              check_buy_button_disable(); // true if the button is disabled
	void              close_click(t_button* button);
	void              create_creature_windows();
	void              create_item_display(t_artifact const& artifact, char* kind, t_window* parent,
                                       t_blacksmith_item_struct* item, i32 index);
	void              creature_double_click(t_creature_array_window* window, i32 slot);
	void              enemy_attack_handler();
	t_creature_stack* get_selected_creature();
	void              hero_select(t_creature_array_window* window, i32 slot);
	void              item_clicked_down(t_button* button, t_blacksmith_item_struct* item);
	void              item_clicked_up(t_button* button, t_blacksmith_item_struct* item);
	void              show_current_creature();
	void              subtract_from_total_cost(i32 amount);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_item_bitmaps;
	t_army*                      m_army;
	t_player*                    m_player;
	t_creature_array_window*     m_creature_window;
	t_bitmap_layer_window*       m_portrait;
	t_blacksmith_item_struct     m_items[k_item_count];
	t_blacksmith_item_struct     m_potions[k_potion_count];
	i32                          m_gold;
	i32                          m_total_cost;
	t_text_window*               m_total_cost_window;
	t_text_window*               m_gold_window;
	t_button*                    m_buy_button;
	i32                          m_selected_slot;
	bool                         m_army_was_shown; // the army may have changed in its dialog
};

#endif
