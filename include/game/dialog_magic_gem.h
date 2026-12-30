// The dialog of a magic gem, which gives a hero of the player's choice a bonus for good.
#ifndef DIALOG_MAGIC_GEM_H
#define DIALOG_MAGIC_GEM_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_adventure_frame;
class t_basic_dialog;
class t_button;
class t_creature_select_window;
class t_creature_stack;
class t_hero;
class t_stationary_adventure_object;

// The names are those of the kinds of the adventure object.
enum t_magic_gem_type
{
	k_opal_of_magic,
	k_sapphire_of_health,
	k_ruby_of_offense,
	k_emerald_of_speed
};

class t_dialog_magic_gem : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_magic_gem(t_adventure_frame* frame);

	// Without a result type in the original too, so that it returns int.
	init_dialog(std::vector<t_hero*> const& heroes, t_magic_gem_type type, t_stationary_adventure_object& object);

	virtual void close_dialog();

protected:
	void cancel_click(t_button* button);
	void close_click(t_button* button);
	void hero_selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_magic_gem_type             m_type;
	t_creature_select_window*    m_hero_window;
	t_hero*                      m_hero;
	std::string                  m_text;
	int                          m_unknown_f0; // Dead in retail (never used): neither the debug build nor Complete names it
	int                          m_hero_index;
}; // SIZE(t_dialog_magic_gem, 0xf8)

void add_to_spell_points(t_hero* hero, int amount); // to the highest number that the hero can have
void give_hero_gem_bonus(t_hero* hero, t_magic_gem_type type, t_basic_dialog* dialog);

#endif
