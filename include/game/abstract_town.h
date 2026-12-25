// What a town of the player and a town in the editor of maps have in common.
//
// Evidence: the type information of the executable has the bases and their places; the constructors
// (0x00414f00 and 0x00415630), read (0x004167e0) and write (0x00416600) have the members.
#ifndef ABSTRACT_TOWN_H
#define ABSTRACT_TOWN_H

#include <bitset>
#include <set>
#include <streambuf>
#include <string>
#include <vector>

#include "abstract_grail_data_source.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "owned_adv_object.h"
#include "town_building.h"
#include "town_image_level.h"
#include "town_type.h"

// The standard events of a town in the campaign editor: Attacked, Captured, Victorious, Entered.
// The names follow the keywords of its texts (town_event_begin_combat_str).
enum t_town_scriptable_event
{
	k_town_event_begin_combat,
	k_town_event_lose_combat,
	k_town_event_win_combat,
	k_town_event_entered,

	k_town_scriptable_event_count
};

class t_external_string;
class t_hero;
class t_progress_handler;
class t_skill_set;

// The events that a player gives a town, in the order in which they are read and written.
//
// Evidence: the type information follows the order in which classes are first named. In all of
// seven editions the continuous events come after the triggerable ones, in six after the timed.
class t_ownable_built_in_event;
class t_ownable_timed_event;
class t_ownable_triggerable_event;
class t_ownable_continuous_event;

extern t_external_string const k_named_object_balloon_help; // "%name" and "%type" of a town

bool is_legal(t_town_type town, t_town_building building); // whether such a town can have the building

class t_abstract_town : public t_owned_adv_object, public t_creature_array, public t_abstract_grail_data_source
{
public:
	t_abstract_town(std::string const& model_name);
	virtual ~t_abstract_town();

	void                                      add_hero_to_nobility_list(t_hero* hero);
	t_hero*                                   get_best_nobility_hero() const;
	std::bitset<k_town_building_count> const& get_buildings() const
	{
		return m_buildings;
	}
	t_creature_array& get_garrison()
	{
		return *this;
	}
	t_creature_array const& get_garrison() const
	{
		return *this;
	}
	int         get_highest_nobility_priority() const;
	int         get_lowest_nobility_priority() const;
	int         get_nobility_bonus() const; // in percent, from the noble who governs the town
	int         get_towndwelling_count() const;
	t_town_type get_type() const
	{
		return m_type;
	}
	// Dead in retail (never called): only an assert asks.
	bool is_hero_in_nobility_list(t_hero* hero) const
	{
		return m_nobility_heroes.find(hero) != m_nobility_heroes.end();
	}
	bool has(t_town_building building) const
	{
		return m_buildings[building];
	}
	bool is_legal(t_town_building building) const
	{
		return ::is_legal(m_type, building);
	}
	void remove_hero_from_nobility_list(t_hero* hero);

	virtual void                                destroy();
	virtual std::string                         get_balloon_help() const;
	virtual t_town_image_level                  get_castle_level() const;
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	virtual int                                 get_magic_dampener_bonus() const;
	virtual std::string                         get_name() const;
	virtual bool                                gets_global_grail_effects(t_town_type town_type) const;
	virtual void                                initialize(t_adventure_map& map);
	virtual bool                                is_deleted_by_deletion_marker() const;
	virtual void                                on_adventure_map_destruction();
	virtual bool                                preplacement(t_adventure_map& map, int pass);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void read_postplacement(t_adventure_map& map);
	virtual void set_owner(int player_number);
	virtual bool write(std::streambuf& stream) const;

protected:
	t_abstract_town(t_abstract_town* other); // takes the creatures of the other

	void         clear_nobility_heroes();
	virtual int  compute_scouting_range() const;
	virtual void post_change();
	bool         read_map_data(std::streambuf& stream, t_progress_handler* handler, bool& has_custom_garrison,
	                           bool& has_custom_buildings, bool& has_custom_school_skills, t_skill_set& allowed_skills,
	                           t_skill_set& required_skills);
	bool         read_map_data(std::streambuf& stream, t_progress_handler* handler, bool& has_custom_garrison,
	                           bool& has_custom_buildings, bool& has_custom_school_skills, t_skill_set& allowed_skills,
	                           t_skill_set& required_skills, int version);

private:
	bool read_ai_importance_from_map(std::streambuf& stream, int version);
	bool read_buildings_from_map(std::streambuf& stream, int version, bool& is_custom);
	bool read_built_in_events_from_map(std::streambuf& stream, int version);
	bool read_continuous_events_from_map(std::streambuf& stream, int version);
	bool read_events(std::streambuf& stream, int version);
	bool read_garrison_from_map(std::streambuf& stream, int version, bool& is_custom);
	bool read_name_from_map(std::streambuf& stream, int version);
	bool read_player_color_from_map(std::streambuf& stream, int version);
	bool read_school_skills_from_map(std::streambuf& stream, int version, bool& is_custom, t_skill_set& allowed_skills,
	                                 t_skill_set& required_skills);
	bool read_timed_events_from_map(std::streambuf& stream, int version);
	bool read_triggerable_events_from_map(std::streambuf& stream, int version);
	bool write_events(std::streambuf& stream) const;

protected:
	int                                                      m_ai_importance; // that the author of the map gives
	std::bitset<k_town_building_count>                       m_buildings;     // that stand
	t_counted_ptr<t_ownable_built_in_event>                  m_built_in_events[k_town_scriptable_event_count];
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  m_continuous_events;
	std::bitset<k_town_building_count>                       m_legal_buildings; // that the map allows
	std::string                                              m_name;
	bool                                                     m_name_is_custom;  // it came from the map
	std::set<t_hero*>                                        m_nobility_heroes; // who are ready to govern the town
	std::vector<t_counted_ptr<t_ownable_timed_event> >       m_timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > m_triggerable_events;
	t_town_type                                              m_type;
};

#endif
