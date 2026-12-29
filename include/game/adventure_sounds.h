// The sounds of the adventure map and of the dialogs.
#ifndef ADVENTURE_SOUNDS_H
#define ADVENTURE_SOUNDS_H

#include <string>

#include "adv_map_point.h"
#include "adv_object_type.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
// Nothing here names a t_sound_cache.
//
// Evidence: in the debug build t_abstract_cache<t_sound> is complete before
// t_counted_ptr<t_playing_sound>, which t_managed_sound has.
#include "sound_cache.h"

class t_adventure_map;
class t_adventure_object;
class t_playing_sound;
class t_sound;

// Evidence: the names are those of the table 0x00a996b0, "dialogue.abandoned_mine" and so on.
// Two more follow the button.
//
// Retail bug: the table has the sounds in the order of their names, shipyard, shrine, sign, but the
// numbers are given as here: a sign (0x14), a shipyard and a ferry (0x15) and a shrine (0x16) each
// play the sound of another.
enum t_dialog_sound_type
{
	k_dialog_sound_abandoned_mine,
	k_dialog_sound_artifact,
	k_dialog_sound_creature_bank,
	k_dialog_sound_experience,
	k_dialog_sound_kingdom_overview,
	k_dialog_sound_level_up,
	k_dialog_sound_luck,
	k_dialog_sound_magi,
	k_dialog_sound_mana,
	k_dialog_sound_marketplace,
	k_dialog_sound_military,
	k_dialog_sound_morale,
	k_dialog_sound_new_class,
	k_dialog_sound_new_month,
	k_dialog_sound_portal,
	k_dialog_sound_power_up,
	k_dialog_sound_puzzle,
	k_dialog_sound_quest,
	k_dialog_sound_recruit,
	k_dialog_sound_sanctuary,
	k_dialog_sound_sign,
	k_dialog_sound_shipyard,
	k_dialog_sound_shrine,
	k_dialog_sound_stables,
	k_dialog_sound_tavern,
	k_dialog_sound_thieves_guild,
	k_dialog_sound_tower,
	k_dialog_sound_treasure,
	k_dialog_sound_treasure_chest,
	k_dialog_sound_university,
	k_dialog_sound_view_world,
	k_dialog_sound_button, // miscellaneous.button
	k_dialog_sound_combat_start,
	k_dialog_sound_cyclops_melee,
	k_dialog_sound_count
};

enum t_adventure_sound_type
{
	k_adventure_sound_town_build,
	k_adventure_sound_dig,
	k_adventure_sound_flag_mine,
	k_adventure_sound_pick_up, // the first of six
	k_adventure_sound_teleport_in = 9,
	k_adventure_sound_teleport_out,
	k_adventure_sound_count
};

// A sound of an object on the map. It is louder the nearer the point is that the player looks at.
class t_managed_sound : public t_counted_object
{
public:
	t_managed_sound(t_adventure_object const& owner, t_level_map_point_2d const& position, t_counted_ptr<t_playing_sound> sound)
		: m_owner(owner)
	{
		m_position = position;
		m_sound = sound;
	}

	void set_former_volume(int volume)
	{
		m_former_volume = volume;
	}
	t_adventure_object const& get_owner() const
	{
		return m_owner;
	}
	t_level_map_point_2d const& get_position() const
	{
		return m_position;
	}
	int get_former_volume() const
	{
		return m_former_volume;
	}
	t_counted_ptr<t_playing_sound> get_sound_ptr()
	{
		return m_sound;
	}
	void set_position(t_level_map_point_2d const& position)
	{
		m_position = position;
	}

private:
	t_adventure_object const&      m_owner;
	t_level_map_point_2d           m_position;
	t_counted_ptr<t_playing_sound> m_sound;
	int                            m_former_volume; // while the game is minimized
}; // SIZE(t_managed_sound, 0x20)

void                  close_active_sounds();
t_cached_ptr<t_sound> get_adventure_sound(t_adventure_sound_type type);
t_cached_ptr<t_sound> get_adventure_sound(t_qualified_adv_object_type const& type);
t_cached_ptr<t_sound> get_dialog_sound(t_dialog_sound_type type);
void                  handle_adventure_sound_minimization(bool minimized);
// Returns NULL if the object plays a sound already, or if the game cannot play this one.
t_counted_ptr<t_managed_sound> play_adventure_sound(t_adventure_object const& owner, t_cached_ptr<t_sound> sound,
                                                    t_level_map_point_2d const& position, int volume, bool fade_in);
// Ends the sound that the object plays as long as it is near.
void stop_owner_sound(t_adventure_object const* object);
// Plays the sounds of the objects near the point and ends those that are too far away.
void update_active_sounds(t_level_map_point_2d point, t_adventure_map const& map);
// Returns the square of the distance, or 0 on another level.
int update_sound(t_level_map_point_2d point, t_managed_sound* sound, bool at_once);

#endif
