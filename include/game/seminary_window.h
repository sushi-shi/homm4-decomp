// The window of a university, a war college or a seminary of a town: the heroes of the army and of
// the town learn the skills that are taught there.
//
// Evidence: the constructor (0x0083d7f0) and the destructor have the members, a t_seminary_window
// has 0x20c bytes; the debug map has the names of the functions.
#ifndef SEMINARY_WINDOW_H
#define SEMINARY_WINDOW_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "screen_rect.h"
#include "skill.h"
#include "text_window.h"
#include "toggle_button.h"
#include "town.h"
#include "window.h"

class t_button;
class t_creature_array_window;
class t_hero;
class t_player;
class t_stationary_adventure_object;

class t_seminary_window : public t_window, public t_adventure_frame_listener
{
public:
	// The other army may be NULL. In a town the first one is the garrison and the
	// other one the visiting army.
	t_seminary_window(t_creature_array* army, t_creature_array* other_army, t_stationary_adventure_object const& object,
	                  std::string const& name, std::vector<t_skill_type> const& skill_types, t_window* parent,
	                  t_adventure_frame* frame);

	virtual void close_dialog();

protected:
	enum
	{
		k_skill_count = k_school_skill_count
	};

	void buy_clicked(t_button* button);
	void choose_skill(t_button* button, int index);
	void close_clicked(t_button* button);
	void create_background();
	void create_buttons();
	void create_rings();
	void create_skill_buttons();
	void create_skill_toggle_button(t_screen_rect rect, t_skill skill, t_window* parent, int index);
	void enable_learn(bool enabled);
	// The skill itself, or one that the hero must learn before it.
	t_skill get_learnable_skill(t_hero& hero, t_skill skill);
	void    hero_selection_change(t_creature_array_window* window, int index);
	void    select_skills(t_hero& hero);
	void    set_text();

	t_creature_array                     m_other_heroes;
	t_stationary_adventure_object const* m_object;
	t_window*                            m_background;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_button*                            m_buy_button;
	t_text_window*                       m_price_window;
	int                                  m_price;
	t_skill                              m_skills[k_skill_count]; // what the selected hero would learn
	t_creature_array                     m_army_heroes;
	int                                  m_funds;
	t_player*                            m_player;
	t_hero*                              m_hero; // the selected one or NULL
	t_counted_ptr<t_toggle_button>       m_skill_buttons[k_skill_count];
	t_button_group                       m_skill_button_group;
	t_cached_ptr<t_bitmap_group>         m_skill_frames;
	int                                  m_skill_index;
	t_counted_ptr<t_text_window>         m_skill_texts[k_skill_count];
	std::vector<t_skill_type>            m_skill_types; // that are taught here
	t_creature_array_window*             m_army_window;
	t_text_window*                       m_text;
	t_creature_array_window*             m_other_army_window; // NULL without a second row
}; // SIZE(t_seminary_window, 0x20c)

#endif
