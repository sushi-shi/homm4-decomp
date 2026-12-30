// The window of a town where the creatures of all dwellings are hired.
#ifndef CASTLE_WINDOW_H
#define CASTLE_WINDOW_H

#include "adventure_frame_listener.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "material.h"
#include "town_building.h"
#include "window.h"

class t_bitmap_group;
class t_bitmap_layer_window;
class t_button;
class t_combat_model_window;
class t_player;
class t_skill_icon;
class t_text_window;
class t_town;
class t_town_window;

class t_castle_window : public t_window, public t_adventure_frame_listener
{
public:
	t_castle_window(t_town* town, t_town_window* town_window, int discount);

	virtual void close_dialog();

protected:
	enum
	{
		k_portal_window = 5, // the last one
		k_creature_window_count
	};

	struct t_castle_creature_window
	{
		enum
		{
			k_cost_count = 3,
			k_ability_count = 4
		};

		t_combat_model_window*      m_model_window;
		t_bitmap_layer_window*      m_cost_icons[k_cost_count];
		t_text_window*              m_cost_texts[k_cost_count];
		t_creature_type             m_creature_type;
		t_text_window*              m_name_text; // with the number of creatures
		t_text_window*              m_growth_text;
		t_text_window*              m_damage_text;
		t_text_window*              m_hit_points_text;
		t_text_window*              m_melee_attack_text;
		t_text_window*              m_melee_defense_text;
		t_text_window*              m_movement_text;
		t_text_window*              m_ranged_attack_text;
		t_text_window*              m_ranged_defense_text;
		t_text_window*              m_shots_text;
		t_text_window*              m_speed_text;
		t_counted_ptr<t_skill_icon> m_ability_icons[k_ability_count];
	}; // SIZE(t_castle_creature_window, 0x5c)

	void close_click(t_button* button);
	void create_creature_window(t_screen_rect& position, t_creature_type type, t_town_building building, int quantity, int index);
	void material_update();
	void purchase_all_click(t_button* button);
	void recruit_creatures(t_button* button, int index);
	void recruit_portal(t_button* button);
	void update_creature_quantity(t_castle_creature_window& window, t_creature_type type, int quantity);
	void update_creature_stats(t_castle_creature_window& window, t_creature_type type, t_town_building building);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_button*                    m_creature_buttons[k_creature_window_count];
	t_castle_creature_window     m_creature_windows[k_creature_window_count];
	int                          m_unknown_314; // Dead in retail (never used): neither the debug build nor Complete names it
	int                          m_discount; // in percent
	t_cached_ptr<t_bitmap_group> m_material_icons;
	t_player*                    m_player;
	int                          m_starting_gold; // Dead in retail (never read)
	t_text_window*               m_material_texts[k_material_count];
	int                          m_creature_count;
	bool                         m_has_portal;
	t_town_window*               m_town_window;
	t_town*                      m_town;
}; // SIZE(t_castle_window, 0x358)

#endif
