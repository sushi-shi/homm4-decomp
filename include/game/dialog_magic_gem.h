// The dialog of a magic gem: the player selects the hero who takes it. Only what the units matched so far use.
//
// Evidence: the constructor 0x006c00b0 has the bases; t_adv_magic_gem::activate_trigger has the size, 0xf8.
#ifndef DIALOG_MAGIC_GEM_H
#define DIALOG_MAGIC_GEM_H

#include <vector>

#include "adventure_frame_listener.h"
#include "window.h"

class t_basic_dialog;
class t_hero;
class t_stationary_adventure_object;

// What the gem gives. The names of the constants are ours, after the bonuses.
enum t_magic_gem_type
{
	k_magic_gem_spell_points,
	k_magic_gem_hit_points,
	k_magic_gem_damage,
	k_magic_gem_speed
};

class t_dialog_magic_gem : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_magic_gem(t_window* parent);

	int init_dialog(std::vector<t_hero*> const& heroes, t_magic_gem_type type, t_stationary_adventure_object& gem);

protected:
	virtual ~t_dialog_magic_gem();

private:
	char m_unknown_cc[0x2c];
};

void add_to_spell_points(t_hero* hero, int amount);
void give_hero_gem_bonus(t_hero* hero, t_magic_gem_type type, t_basic_dialog* dialog);

#endif
