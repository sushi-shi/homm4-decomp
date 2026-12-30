// Shows what is known about an army while the right mouse button is down.
#ifndef ARMY_INFO_WINDOW_H
#define ARMY_INFO_WINDOW_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "skill.h"
#include "skill_icon.h"
#include "window.h"

class t_adventure_frame;
class t_bitmap_layer_window;
class t_button;
class t_creature_array;
class t_creature_info_window;
class t_external_string;
class t_luck_icon_window;
class t_morale_icon_window;
class t_text_window;

class t_army_info_window : public t_window, public t_adventure_frame_listener
{
public:
	enum
	{
		k_skill_count = 5
	};

	t_army_info_window(t_creature_array* army, t_skill_mastery information_level, t_window* parent);

	virtual void close_dialog();

protected:
	void army_select(t_creature_info_window* window, int slot);
	void close_click(t_button* button);
	void create_buttons();
	void create_icons();
	void create_text_windows();
	void open_army_click(t_button* button);
	void open_garrison_click(t_button* button);
	void open_town_click(t_button* button);
	void show_skills();
	void show_stats();

	t_text_window*                       m_alignment_text;
	t_creature_array*                    m_army;
	t_counted_ptr<t_counted_object>      m_army_object; // keeps the army while the window is open
	t_cached_ptr<t_bitmap_group>         m_army_layout;
	t_bitmap_layer_window*               m_background;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_creature_info_window*              m_creatures;
	t_text_window*                       m_damage_text;
	t_text_window*                       m_experience_text;
	t_counted_ptr<t_bitmap_layer_window> m_experience_icon;
	t_text_window*                       m_hit_points_text;
	bool                                 m_is_boat;
	t_text_window*                       m_level_text; // the class and the level of a hero, or the name of a creature
	t_luck_icon_window*                  m_luck_icon;
	t_text_window*                       m_luck_text;
	t_text_window*                       m_melee_attack_text;
	t_text_window*                       m_melee_defense_text;
	t_morale_icon_window*                m_morale_icon;
	t_text_window*                       m_morale_text;
	t_text_window*                       m_movement_text;
	t_text_window*                       m_unknown_124; // Dead in retail (never used): neither the debug build nor Complete names it
	t_text_window*                       m_ranged_attack_text;
	t_text_window*                       m_ranged_defense_text;
	t_skill_mastery                      m_information_level;
	int                                  m_selected; // the place of the creature, or k_no_slot
	t_text_window*                       m_shots_text;
	t_text_window*                       m_spell_points_text;
	t_text_window*                       m_speed_text;
	t_text_window*                       m_unknown_144; // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_skill_icon>          m_skills[k_skill_count];
	int                                  m_unknown_15c[3]; // Dead in retail (never used): neither the debug build nor Complete names them
	t_text_window*                       m_outcome_text; // of a battle against the army that the player has selected
}; // SIZE(t_army_info_window, 0x16c)

void run_army_info_window(t_creature_array* army, t_adventure_frame* frame);

extern t_external_string const k_text_shots;

#endif
