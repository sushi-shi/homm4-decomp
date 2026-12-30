#include "precompiled.h"

#include "adventure_sounds.h"

#include <string>
#include <vector>

#include "adv_object_type_properties.h"
#include "adventure_map.h"
#include "adventure_object.h"
#include "enum_operators.h"
#include "main_window.h"
#include "music.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "stationary_adventure_object.h"

namespace
{
	i32 const k_sound_range = 12; // in cells
	i32 const k_minimized_volume = -9990;

	// Ours, not proven: that t_managed_sound_iterator is declared here.
	typedef std::vector<t_counted_ptr<t_managed_sound> > t_managed_sound_list;
	typedef t_managed_sound_list::iterator               t_managed_sound_iterator;

	// The sounds of a major subtype: its own and those of its minor subtypes.
	class t_major_type_sounds
	{
	public:
		t_cached_ptr<t_sound> get_sound(t_qualified_adv_object_type const& type, t_adv_object_type_properties const& properties,
                                  t_sound_cache const& default_sound);
		t_cached_ptr<t_sound> get_major_sound(t_qualified_adv_object_type const& type, t_sound_cache& minor_sound,
                                        t_sound_cache const& default_sound);

	private:
		t_sound_cache              m_sound;
		std::vector<t_sound_cache> m_minor_sounds;
	};

	class t_adv_object_sound
	{
	public:
		t_cached_ptr<t_sound> get_sound(t_qualified_adv_object_type const& type);

	private:
		t_sound_cache                    m_sound;
		std::vector<t_major_type_sounds> m_major_sounds;
	};

	class t_adv_object_sounds
	{
	public:
		t_adv_object_sounds();

		t_cached_ptr<t_sound> get_sound(t_qualified_adv_object_type const& type)
		{
			t_adv_object_type object_type = type.get(); // Never read

			return m_sounds[type.get()].get_sound(type);
		}

	private:
		std::vector<t_adv_object_sound> m_sounds;
	};

	std::string adventure_sounds[k_adventure_sound_count] = {
		"miscellaneous.town_build", "miscellaneous.dig",        "miscellaneous.flag_mine",   "miscellaneous.pick_up.01",
		"miscellaneous.pick_up.02", "miscellaneous.pick_up.03", "miscellaneous.pick_up.04",  "miscellaneous.pick_up.05",
		"miscellaneous.pick_up.06", "miscellaneous.teleport_in", "miscellaneous.teleport_out"
	};

	// Retail bug: the name of the sound of a magi has a space at the end. Nothing asks for it.
	std::string dialog_sounds[k_dialog_sound_count] = {
		"dialogue.abandoned_mine",   "dialogue.artifact",      "dialogue.creature_bank",  "dialogue.experience",
		"dialogue.kingdom_overview", "dialogue.level_up",      "dialogue.luck",           "dialogue.magi ",
		"dialogue.mana",             "dialogue.marketplace",   "dialogue.military",       "dialogue.morale",
		"dialogue.new_class",        "dialogue.new_month",     "dialogue.portal",         "dialogue.power_up",
		"dialogue.puzzle",           "dialogue.quest",         "dialogue.recruit",        "dialogue.sanctuary",
		"dialogue.shipyard",         "dialogue.shrine",        "dialogue.sign",           "dialogue.stables",
		"dialogue.tavern",           "dialogue.thieves_guild", "dialogue.tower",          "dialogue.treasure",
		"dialogue.treasure_chest",   "dialogue.university",    "dialogue.view_world",     "miscellaneous.button",
		"combat.start",              "cyclops.melee"
	};

	t_managed_sound_list active_sounds;
}

static std::string get_adv_keyword(t_qualified_adv_object_type const& type)
{
	std::string                         result = "adv_object.";
	t_adv_object_type_properties const& properties = get_adv_object_type_properties(type.get());

	result += properties.get_keyword();
	return result;
}

// With the major subtype.
static std::string get_major_keyword(t_qualified_adv_object_type const& type)
{
	std::string                                  result = get_adv_keyword(type);
	t_adv_object_type_properties const&          properties = get_adv_object_type_properties(type.get());
	t_adv_object_major_subtype_properties const& major_properties = properties.get_subtype_properties(type.major_subtype());

	result += '.';
	result += major_properties.get_keyword();
	return result;
}

namespace
{
	// Looks at 12 by 12 cells around the point, so none is too far away and a sound begins within 6
	// cells. It ends only beyond k_sound_range.
	void play_sounds_for_nearby_adventure_objects(t_level_map_point_2d point, t_adventure_map const& map)
	{
		for (i32 i = 0; i < k_sound_range; i++)
			for (i32 j = 0; j < k_sound_range; j++)
			{
				i32 row_offset = i - k_sound_range / 2;
				i32 column_offset = j - k_sound_range / 2;
				i32 row = point.row + row_offset;
				i32 column = point.column + column_offset;
				i32 distance = column_offset * column_offset + row_offset * row_offset;

				if (distance <= k_sound_range * k_sound_range)
				{
					t_level_map_point_2d position(row, column, point.level);

					if (!map.is_valid(t_map_point_2d(position)))
						continue;

					t_abstract_adventure_tile const& tile = map.get_tile(position);

					for (i32 k = 0; k < tile.get_intersecting_object_count(); k++)
					{
						i32 id = tile.get_intersecting_object_id(k);

						if (id != k_no_object)
						{
							t_adventure_object const&            object = map.get_adv_object(id);
							t_stationary_adventure_object const* stationary
							    = dynamic_cast<t_stationary_adventure_object const*>(&object);

							if (stationary != NULL)
							{
								t_qualified_adv_object_type type = stationary->get_type();
								t_cached_ptr<t_sound>       sound = get_adventure_sound(type);

								if (sound)
									play_adventure_sound(object, sound, position, k_silent + 1, false);
							}
						}
					}
				}
			}
	}
}

t_cached_ptr<t_sound> get_adventure_sound(t_adventure_sound_type type)
{
	static t_sound_cache adventure_sound_caches[k_adventure_sound_count];
	static bool adventure_sounds_are_set = false;

	if (!adventure_sounds_are_set)
	{
		for (t_adventure_sound_type i = k_adventure_sound_town_build; i < k_adventure_sound_count; enum_incr(i))
			adventure_sound_caches[i] = t_sound_cache(adventure_sounds[i]);
		adventure_sounds_are_set = true;
	}

	t_cached_ptr<t_sound> result = adventure_sound_caches[type].get();

	return result;
}

t_cached_ptr<t_sound> get_dialog_sound(t_dialog_sound_type type)
{
	static t_sound_cache dialog_sound_caches[k_dialog_sound_count];
	static bool dialog_sounds_are_set = false;

	if (!dialog_sounds_are_set)
	{
		for (t_dialog_sound_type i = k_dialog_sound_abandoned_mine; i < k_dialog_sound_count; enum_incr(i))
			dialog_sound_caches[i] = t_sound_cache(dialog_sounds[i]);
		dialog_sounds_are_set = true;
	}

	t_cached_ptr<t_sound> result = dialog_sound_caches[type].get();

	return result;
}

// Retail bug: the first call for a major subtype does not set minor_sound, so the minor
// subtype keeps a name that has no sound. Of each kind of mine those that look to one side,
// left or right, are heard once, and then not again before the game is started anew: the side
// that was asked for first.
t_cached_ptr<t_sound> t_major_type_sounds::get_major_sound(t_qualified_adv_object_type const& type, t_sound_cache& minor_sound,
                                                           t_sound_cache const& default_sound)
{
	if (m_sound.is_valid())
	{
		minor_sound = m_sound;
		return m_sound.get();
	}

	t_cached_ptr<t_sound> result;

	m_sound = t_sound_cache(get_major_keyword(type));
	result = m_sound.get();
	if (!result)
	{
		m_sound = default_sound;
		result = default_sound.get();
	}
#if HOMM4_FIX_BUGS
	minor_sound = m_sound;
#endif
	return result;
}

t_cached_ptr<t_sound> t_major_type_sounds::get_sound(t_qualified_adv_object_type const&  type,
                                                     t_adv_object_type_properties const& properties,
                                                     t_sound_cache const&                default_sound)
{
	t_adv_object_major_subtype_properties const& major_properties = properties.get_subtype_properties(type.major_subtype());
	t_sound_cache                                sound; // Unused

	if (major_properties.has_subtypes())
	{
		if (m_minor_sounds.empty())
			m_minor_sounds.resize(major_properties.get_subtype_count());
		if (m_minor_sounds[type.minor_subtype()].is_valid())
			return m_minor_sounds[type.minor_subtype()].get();

		t_adv_object_minor_subtype_properties const& minor_properties
		    = major_properties.get_subtype_properties(type.minor_subtype());
		std::string                                  keyword = get_major_keyword(type);

		keyword += '.';
		keyword += minor_properties.get_keyword();
		m_minor_sounds[type.minor_subtype()] = t_sound_cache(keyword);

		t_cached_ptr<t_sound> result = m_minor_sounds[type.minor_subtype()].get();

		if (result)
			return result;
		return get_major_sound(type, m_minor_sounds[type.minor_subtype()], default_sound);
	}

	t_sound_cache minor_sound;

	return get_major_sound(type, minor_sound, default_sound);
}

t_cached_ptr<t_sound> t_adv_object_sound::get_sound(t_qualified_adv_object_type const& type)
{
	t_adv_object_type_properties const& properties = get_adv_object_type_properties(type.get());
	std::string                         keyword = "adv_object.";

	keyword += properties.get_keyword();
	if (!m_sound.is_valid())
		m_sound = t_sound_cache(keyword);
	if (properties.has_subtypes())
	{
		if (m_major_sounds.empty())
			m_major_sounds.resize(properties.get_subtype_count());

		t_cached_ptr<t_sound> result = m_major_sounds[type.major_subtype()].get_sound(type, properties, m_sound);

		if (result)
			return result;
	}
	return m_sound.get();
}

t_adv_object_sounds::t_adv_object_sounds()
{
	m_sounds.resize(k_adv_object_type_count);
}

t_cached_ptr<t_sound> get_adventure_sound(t_qualified_adv_object_type const& type)
{
	static t_adv_object_sounds object_sounds;

	return object_sounds.get_sound(type);
}

// Stops the music and turns the sounds down while another window is active, and undoes both
// afterwards. The two flags are never cleared, which does no harm: the music is noted anew each
// time the game stops being active.
void handle_adventure_sound_minimization(bool minimized)
{
	static t_sound_cache music;
	static bool was_minimized = false;
	static bool music_was_stopped = false;

	if (!minimized && !was_minimized)
		return;
	if (minimized)
		was_minimized = true;
	if (music_was_stopped && !minimized)
		play_music(music);
	else if (minimized)
	{
		music_was_stopped = true;
		music = get_music_playing();
		stop_music();
	}
	for (t_managed_sound_iterator i = active_sounds.begin(); i != active_sounds.end(); ++i)
	{
		t_managed_sound* sound = *i;

		if (minimized)
		{
			sound->set_former_volume(sound->get_sound_ptr()->get_volume());
			sound->get_sound_ptr()->set_volume(k_minimized_volume, false);
		}
		else if (sound->get_sound_ptr())
			sound->get_sound_ptr()->set_volume(sound->get_former_volume(), false);
	}

	// Ours, not proven.
	bool is_minimized = false;
	bool music_is_stopped = false;
}

void stop_owner_sound(t_adventure_object const* object)
{
	for (t_managed_sound_iterator i = active_sounds.begin(); i != active_sounds.end(); ++i)
	{
		t_managed_sound* sound = *i;

		if (&sound->get_owner() == object)
			sound->get_sound_ptr()->stop(true);
	}
}

t_counted_ptr<t_managed_sound> play_adventure_sound(t_adventure_object const& owner, t_cached_ptr<t_sound> sound,
                                                    t_level_map_point_2d const& position, i32 volume, bool fade_in)
{
	for (t_managed_sound_iterator i = active_sounds.begin(); i != active_sounds.end(); ++i)
	{
		t_managed_sound* active_sound = *i;

		if (&active_sound->get_owner() == &owner)
			return NULL;
	}

	t_counted_ptr<t_playing_sound> playing_sound = sound->play(volume, true, fade_in);

	if (playing_sound && playing_sound->is_playing())
	{
		t_counted_ptr<t_managed_sound> result = new t_managed_sound(owner, position, playing_sound);

		update_sound(position, result.get(), false);
		active_sounds.push_back(result);
		return result;
	}
	return NULL;
}

i32 update_sound(t_level_map_point_2d point, t_managed_sound* sound, bool at_once)
{
	t_level_map_point_2d const& position = sound->get_position();
	i32                         distance = 0;

	if (point.level == position.level && sound->get_sound_ptr()->is_playing())
	{
		i32 row = point.row - position.row;
		i32 column = point.column - position.column;

		distance = row * row + column * column;
		if (distance <= k_sound_range * k_sound_range)
		{
			i32 volume = static_cast<i32>((get_sound_volume() - k_silent)
                                 * (1.0f - distance / static_cast<float>(k_sound_range * k_sound_range)))
			             + k_silent;

			sound->set_former_volume(volume);
			if (is_game_inactive())
				volume = k_minimized_volume;
			sound->get_sound_ptr()->set_volume(volume, !at_once);
		}
	}
	return distance;
}

// With an empty pointer in the list the loop here and the one in close_active_sounds would never
// end; nothing puts one in.
void update_active_sounds(t_level_map_point_2d point, t_adventure_map const& map)
{
	play_sounds_for_nearby_adventure_objects(point, map);

	t_managed_sound_iterator i = active_sounds.begin();

	while (i != active_sounds.end())
	{
		t_managed_sound* sound = *i;

		if (sound != NULL)
		{
			i32                         distance = update_sound(point, sound, false);
			t_level_map_point_2d const& position = sound->get_position();

			if (!sound->get_sound_ptr()->is_playing() || point.level != position.level || distance > k_sound_range * k_sound_range)
			{
				sound->get_sound_ptr()->stop(true);
				i = active_sounds.erase(i);
				continue;
			}
			++i;
		}
	}
}

void close_active_sounds()
{
	t_managed_sound_iterator i = active_sounds.begin();

	while (i != active_sounds.end())
	{
		t_managed_sound* sound = *i;

		if (sound != NULL)
		{
			sound->get_sound_ptr()->fade_out(true);
			i = active_sounds.erase(i);
		}
	}
}
