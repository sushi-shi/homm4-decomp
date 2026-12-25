// The window with the armies, the heroes and the towns of a player and with what they earn.
//
// Evidence: the debug map has the names of the class and its functions, except for those of the listener.
#ifndef KINGDOM_OVERVIEW_WINDOW_H
#define KINGDOM_OVERVIEW_WINDOW_H

#include "adv_map_point.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "skill_icon.h"
#include "window.h"

#include <vector>

class t_adventure_map_window;
class t_army;
class t_button;
class t_creature_array;
class t_hero;
class t_luck_icon_window;
class t_morale_icon_window;
class t_player;
class t_scrollbar;
class t_text_window;
class t_toggle_button;
class t_town;

class t_kingdom_overview_window : public t_window, public t_adventure_frame_listener
{
public:
	t_kingdom_overview_window(t_window* parent, t_adventure_frame* frame, t_player* player);

protected:
	enum
	{
		k_visible_armies = 5,
		k_visible_heroes = 5,
		k_visible_towns = 3,
		k_skill_rows = 5,
		k_skill_columns = 4
	};

	void army_leader_clicked(t_button* button, t_army* army, int index);
	void army_leader_double_clicked(t_button* button, t_army* army);
	void army_list_click(t_button* button);
	void army_list_scrollbar_move(t_scrollbar* scrollbar, int position);
	void clear_army_list()
	{
		m_army_list_window->close(true);
		m_army_list_window = 0;
		m_army_highlight = 0;
		m_army_frames.clear();
	}
	void clear_hero_list();
	void clear_town_list()
	{
		m_town_list_window->close(true);
		m_town_list_window = 0;
		m_town_frames.clear();
	}
	void close_click(t_button* button);
	void create_army_frame(t_army* army, int index);
	void create_army_leader_frame(t_window* frame, t_army* army);
	void create_army_list_screen();
	void create_hero_frame(t_hero* hero, t_level_map_point_2d position, int index);
	void create_hero_list_screen();
	void create_skill_frames();
	void create_town_frame(t_town* town);
	void create_town_list_screen();
	void display_hero_stats(t_hero const* hero, t_creature_array* army);
	void hero_bio_clicked(t_button* button);
	void hero_list_click(t_button* button);
	void hero_list_scrollbar_move(t_scrollbar* scrollbar, int position);
	void hero_portrait_clicked(t_button* button, int index);
	void hero_portrait_double_clicked(t_button* button, int index);
	void hero_spellbook_clicked(t_button* button);
	void hide_army_list_screen()
	{
		m_army_list_window->set_visible(false);
	}
	void hide_hero_list_screen()
	{
		m_hero_list_window->set_visible(false);
	}
	void hide_town_list_screen()
	{
		m_town_list_window->set_visible(false);
	}
	void show_army_list_screen(int position);
	void show_hero_list_screen(int position);
	void show_skill_frames(t_hero const* hero);
	void show_town_list_screen(int position);
	void town_image_clicked(t_button* button, t_town* town);
	void town_image_double_clicked(t_button* button, t_town* town);
	void town_list_click(t_button* button);
	void town_list_scrollbar_move(t_scrollbar* scrollbar, int position);

	virtual void close_dialog();
	virtual void on_armies_changed(); // the armies have changed
	virtual void on_towns_changed();  // the towns have changed

	t_adventure_map_window*              m_map_window;
	t_counted_ptr<t_bitmap_layer_window> m_army_highlight;
	t_window*                            m_army_list_window;
	t_cached_ptr<t_bitmap_group>         m_army_layout;
	int                                  m_first_visible_army;
	int                                  m_selected_army;
	std::vector<t_window*>               m_army_frames;
	t_cached_ptr<t_bitmap_group>         m_layout;
	t_counted_ptr<t_skill_icon>          m_skill_icons[k_skill_rows][k_skill_columns];
	std::vector<t_hero*>                 m_heroes;
	std::vector<t_creature_array*>       m_hero_armies; // where they are
	t_bitmap_layer_window*               m_hero_background;
	t_cached_ptr<t_bitmap_group>         m_hero_layout;
	std::vector<t_level_map_point_2d>    m_hero_positions;
	t_window*                            m_hero_list_window;
	int                                  m_selected_hero;
	int                                  m_first_visible_hero;
	std::vector<t_window*>               m_hero_frames;
	t_luck_icon_window*                  m_luck_window;
	t_morale_icon_window*                m_morale_window;
	t_player*                            m_player;
	std::vector<t_toggle_button*>        m_hero_buttons;
	t_scrollbar*                         m_scrollbar;
	t_window*                            m_town_list_window;
	t_cached_ptr<t_bitmap_group>         m_town_layout;
	int                                  m_first_visible_town;
	std::vector<t_window*>               m_town_frames;
	t_text_window*                       m_damage_text;
	t_text_window*                       m_experience_text;
	t_counted_ptr<t_bitmap_layer_window> m_experience_icon;
	t_text_window*                       m_hit_points_text;
	t_text_window*                       m_luck_text;
	t_text_window*                       m_movement_text;
	t_text_window*                       m_morale_text;
	t_text_window*                       m_spell_points_text;
	t_text_window*                       m_speed_text;
};

#endif
