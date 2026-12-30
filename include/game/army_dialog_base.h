// What the dialogs of an army, of the creatures in a town and of a garrison have in common: two
// rows of creatures, and the values, skills and artifacts of the one that is selected.
#ifndef ARMY_DIALOG_BASE_H
#define ARMY_DIALOG_BASE_H

#include "adventure_frame_listener.h"
#include "army.h"
#include "artifact_type.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "creature_type.h"
#include "drag_artifact.h"
#include "key_event.h"
#include "skill_icon.h"
#include "text_window.h"
#include "toggle_button.h"
#include "window.h"

#include <string>
#include <vector>

class t_adv_artifact_pile;
class t_adventure_frame;
class t_bitmap_group_cache;
class t_bitmap_layer_cache_window;
class t_combat_model_window;
class t_external_string;
class t_hero;
class t_luck_icon_window;
class t_morale_icon_window;
class t_scrollbar;
class t_town;
struct t_adv_map_point;
struct t_spellbook_window_data;

class t_army_dialog_base : public t_bitmap_layer_window,
                           public t_drag_artifact_source_holder,
                           public t_adventure_frame_listener
{
public:
	// The army may be NULL.
	t_army_dialog_base(t_creature_array* creatures, t_army* army, t_adventure_frame* frame, int selected_slot);

	virtual void accept_artifact_drag(t_drag_artifact* drag, t_drag_artifact_source* window);
	virtual void artifact_accepted(t_drag_artifact_source* source, t_window* window);
	virtual void begin_artifact_drag(t_drag_artifact_source* window);
	bool         can_accept(t_drag_artifact* drag, t_drag_artifact_source* window) const;
	virtual void close_dialog();
	virtual bool menu_click(int command);
	virtual void restore(t_drag_artifact_source* window);
	virtual void on_armies_changed();
	virtual void update_artifacts();
	void         update_statistics();

protected:
	void                   biography_click(t_button* button);
	void                   cancel_divide_mode();
	virtual bool           cast_spell(t_spellbook_window_data const& data) const;
	bool                   check_for_allied(); // whether one of the two rows cannot be changed
	void                   close_click(t_button* button);
	virtual void           close_creature_windows();
	t_button*              create_button(std::string const& name, t_bitmap_group* bitmaps);
	void                   create_artifact_icons();
	void                   create_buttons();
	void                   create_creature_windows();
	void                   create_hero_artifact_icons();
	void                   create_icons();
	void                   create_skill_icons();
	void                   create_text_boxes();
	t_toggle_button*       create_toggle_button(std::string const& name);
	void                   dismiss_creature(t_button* button);
	void                   divide_clicked(t_button* button);
	void                   formation_loose(t_button* button);
	void                   formation_square(t_button* button);
	void                   formation_tight(t_button* button);
	virtual void           get_artifact_pile_position(t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile) = 0;
	t_creature_array*      get_selected_army() const
	{
		return m_selected_army;
	}
	int get_selected_slot() const
	{
		return m_selected_slot;
	}
	t_stack_with_backpack* get_selected_stack();
	virtual void           get_transfer_costs(int& creature_cost, int& army_cost) const;
	void                   handle_selected_stack_removal();
	void                   hide_potions(t_button* button);
	void                   highlight_artifact_slots();
	virtual bool           is_restricted(bool army) const; // the army or the other creatures
	bool                   is_restricted(t_creature_array const* creatures) const;
	virtual bool           key_down(t_key_event event);
	void                   move_down_clicked(t_button* button);
	void                   move_up_clicked(t_button* button);
	virtual void           on_close();
	void                   scrollbar_move(t_scrollbar* scrollbar, int position);
	void                   select(t_creature_array_window* window, int slot);
	void                   select_leader();
	void                   set_artifact_icons(t_creature_stack& stack);
	void                   set_skill_icons(t_hero const* hero);
	void                   set_skill_icons(t_creature_type type);
	void                   spellbook_click(t_button* button);

	enum
	{
		k_backpack_size = 10,
		k_skill_columns = 4,
		k_skill_rows = 5
	};

	t_army*                                m_army;
	t_counted_ptr<t_creature_array_window> m_army_window;
	t_counted_ptr<t_bitmap_layer_window>   m_shots_icon;
	// Evidence: the debug build constructs and destroys vectors of points and of windows for this
	// class, the points first. That the third vector is one of windows is chosen.
	std::vector<t_screen_point>            m_unknown_e0;  // Dead in retail (never used): nothing names it
	t_counted_ptr<t_creature_array_window> m_creature_window;
	std::vector<t_bitmap_layer_window*>    m_unknown_f4;  // Dead in retail (never used): nothing names it
	std::vector<t_bitmap_layer_window*>    m_unknown_104; // Dead in retail (never used): nothing names it
	t_drag_artifact_source*                m_artifact_windows[k_artifact_slot_hero_count];
	t_drag_artifact_source*                m_backpack_windows[k_backpack_size];
	t_counted_ptr<t_window>                m_unknown_174; // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_window>                m_unknown_178; // Dead in retail (never used): neither the debug build nor Complete names it
	int                                    m_backpack_offset;
	t_scrollbar*                           m_backpack_scrollbar;
	bool                                   m_potions_are_hidden; // they stand behind the other artifacts
	t_counted_ptr<t_window>                m_unknown_188;        // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_text_window>           m_class_text;
	t_combat_model_window*                 m_combat_model_window;
	t_creature_array*                      m_creatures;
	t_counted_ptr<t_bitmap_layer_window>   m_creature_background;
	t_counted_ptr<t_text_window>           m_creature_text;
	t_window_list                          m_creature_windows; // seen while no hero is selected
	t_luck_icon_window*                    m_luck_window;
	t_text_window*                         m_luck_text;
	t_morale_icon_window*                  m_morale_window;
	t_text_window*                         m_morale_text;
	t_counted_ptr<t_text_window>           m_damage_text;
	t_counted_ptr<t_button>                m_dismiss_button;
	t_counted_ptr<t_text_window>           m_experience_text;
	t_counted_ptr<t_bitmap_layer_window>   m_experience_icon;
	t_button_group                         m_formation_buttons;
	t_counted_ptr<t_text_window>           m_hit_points_text;
	t_counted_ptr<t_bitmap_layer_window>   m_hero_background;
	t_counted_ptr<t_bitmap_layer_window>   m_hero_inventory;
	t_cached_ptr<t_bitmap_group>           m_hero_inventory_bitmaps;
	t_window_list                          m_hero_windows; // seen while a hero is selected
	t_counted_ptr<t_button>                m_hide_potions_button; // the picture seen while they are hidden
	t_counted_ptr<t_button>                m_show_potions_button; // the picture seen while the potions show
	t_counted_ptr<t_bitmap_layer_window>   m_slot_highlights[k_artifact_slot_hero_count];
	bool                                   m_is_army_active; // the arrow keys move in the row of the army
	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	t_counted_ptr<t_text_window>           m_melee_attack_text;
	t_counted_ptr<t_bitmap_layer_window>   m_melee_attack_icon;
	t_counted_ptr<t_text_window>           m_melee_defense_text;
	t_counted_ptr<t_bitmap_layer_window>   m_melee_defense_icon;
	t_button*                              m_move_down_button;
	t_button*                              m_move_garrison_down_button;
	t_button*                              m_move_tombstone_down_button;
	t_button*                              m_move_tombstone_up_button;
	t_button*                              m_move_up_button;
	t_counted_ptr<t_text_window>           m_movement_text;
	t_counted_ptr<t_text_window>           m_name_text;
	t_bitmap_layer_cache_window*           m_portrait_window;
	t_counted_ptr<t_button>                m_portrait_button;
	t_counted_ptr<t_text_window>           m_ranged_attack_text;
	t_counted_ptr<t_bitmap_layer_window>   m_ranged_attack_icon;
	t_counted_ptr<t_text_window>           m_ranged_defense_text;
	t_counted_ptr<t_bitmap_layer_window>   m_ranged_defense_icon;
	t_counted_ptr<t_bitmap_layer_window>   m_ring_background;
	t_creature_array*                      m_selected_army;
	t_creature_array_window*               m_selected_window;
	int                                    m_selected_slot;
	t_counted_ptr<t_text_window>           m_shots_text;
	t_counted_ptr<t_window>                m_unknown_2a0; // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_skill_icon>            m_skill_icons[k_skill_rows][k_skill_columns];
	t_counted_ptr<t_text_window>           m_speed_text;
	t_counted_ptr<t_text_window>           m_spell_points_text;
	t_counted_ptr<t_bitmap_layer_window>   m_spell_points_icon;
	t_counted_ptr<t_button>                m_spellbook_button;
	t_counted_ptr<t_toggle_button>         m_split_button;
}; // SIZE(t_army_dialog_base, 0x308)

// The dialog of the creatures in a town, or of the army that visits it.
class t_army_dialog_town : public t_army_dialog_base
{
public:
	t_army_dialog_town(t_creature_array* creatures, t_army* army, t_adventure_frame* frame, t_creature_array* selected,
	                   t_town* town, int slot);

	virtual void on_towns_changed();

protected:
	virtual void get_artifact_pile_position(t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile);

	t_town* m_town;
}; // SIZE(t_army_dialog_town, 0x30c)

extern t_bitmap_group_cache    g_army_layout;
extern t_external_string const k_text_infinity_abbreviation;
extern t_external_string const k_text_not_applicable;

#endif
