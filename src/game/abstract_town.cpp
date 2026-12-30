#include "precompiled.h"

#include "map_point_2d_list.h"
#include "adv_object_model_cache.h"
#include "abstract_town.h"

#include "abstract_script_action.h"
#include "adventure_map.h"
#include "enum_operators.h"
#include "external_string.h"
#include "hero.h"
#include "map_version.h"
#include "ownable_event.h"
#include "player.h"
#include "replace_keywords.h"
#include "skill_set.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"

#include <algorithm>
#include <assert.h>
#include <limits>

t_external_string const k_named_object_balloon_help("named_object_balloon_help");

// read_map_data takes nothing older. What the functions below have for older
// versions is never reached.
static int const k_oldest_map_version = k_oldest_abstract_town_map_version;
static int const k_map_version = k_abstract_town_map_version_with_ai_importance;

// What t_abstract_town reads of a town in a saved game, by the versions of t_town that brought it.
static int const k_version_with_events = 5;
static int const k_version_with_event_versions = 9;
static int const k_version_with_custom_name_flag = 10;
static int const k_version_with_patrol = 14; // and with the place of the garrison
static int const k_version_with_ai_importance = 16;
static int const k_version_with_creature_array_version = 19;

namespace
{
bool read_old_built_in_event(std::streambuf& stream, int script_version, t_ownable_built_in_event& event)
{
	if (!get<unsigned char>(stream))
		return true;

	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

	if (script.get() == NULL)
		return false;
	event.set_script(script);
	return true;
}

VA(0x00414d40, 0x1b4)
bool read_old_timed_event(std::streambuf& stream, int script_version, t_ownable_timed_event& event)
{
	int  first_occurrence = get<unsigned short>(stream);
	int  recurrence_interval = get<unsigned short>(stream);
	bool has_executed = false;

	if (script_version >= 1)
	{
		get<bool>(stream); // whether it runs only during the turn of the owner
		has_executed = get<bool>(stream);
	}

	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

	if (script.get() == NULL)
		return false;
	event.set_first_occurrence(first_occurrence);
	event.set_recurrence_interval(recurrence_interval);
	if (has_executed)
		event.set_execution_flag();
	else
		event.clear_execution_flag();
	event.set_script(script);
	return true;
}

}

VA(0x00414f00, 0x312)
t_abstract_town::t_abstract_town(std::string const& model_name)
	: t_owned_adv_object(model_name)
{
	visit_town(this);
	m_type = k_town_neutral;
	m_ai_importance = k_ai_importance_normal;
	m_name_is_custom = false;
	m_buildings.set(k_building_village_hall);
	m_buildings.set(k_building_prison);
	m_legal_buildings.set();

	std::fill(m_built_in_events, m_built_in_events + k_town_scriptable_event_count,
	          t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event));
}

// Retail bug: a hero whom the map puts into a random town already governs that town, and one who
// governs a town and is the best there does not change. So the hero goes on governing the object
// of the map in place of the real town, which gets nothing of the skill Nobility.
VA(0x00415630, 0x335)
t_abstract_town::t_abstract_town(t_abstract_town* other)
	: t_owned_adv_object(*other), t_creature_array(other)
{
	visit_town(this);
	m_buildings = other->m_buildings;
	m_buildings.set(k_building_village_hall);
	m_buildings.set(k_building_prison);
	std::copy(other->m_built_in_events, other->m_built_in_events + k_town_scriptable_event_count, m_built_in_events);
	m_continuous_events = other->m_continuous_events;
	m_legal_buildings = other->m_legal_buildings;
	m_name = other->m_name;
	m_name_is_custom = other->m_name_is_custom;
	m_timed_events = other->m_timed_events;
	m_triggerable_events = other->m_triggerable_events;
	m_type = other->m_type;
	m_ai_importance = other->m_ai_importance;
}

VA(0x00415b70, 0x255)
t_abstract_town::~t_abstract_town()
{
	clear_nobility_heroes();
}

VA(0x00415dd0, 0x30)
void t_abstract_town::on_adventure_map_destruction()
{
	clear_nobility_heroes();
	t_owned_adv_object::on_adventure_map_destruction();
}

void t_abstract_town::clear_nobility_heroes()
{
	while (!m_nobility_heroes.empty())
		(*m_nobility_heroes.begin())->clear_nobility_town();
}

VA(0x00415e00, 0x3f)
int t_abstract_town::get_towndwelling_count() const
{
	int             result = 0;
	t_town_building building;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (has(building))
			result++;
	}
	assert(result <= 5);
	return result;
}

VA(0x00415e40, 0x32)
t_town_image_level t_abstract_town::get_castle_level() const
{
	if (m_buildings[k_building_castle])
		return k_town_image_castle;
	if (m_buildings[k_building_citadel])
		return k_town_image_citadel;
	if (m_buildings[k_building_fort])
		return k_town_image_fort;
	return k_town_image_village;
}

VA(0x00415e80, 0xe)
t_abstract_grail_data_source const& t_abstract_town::get_grail_data() const
{
	return *this;
}

VA(0x00415e90, 0x12e)
std::string t_abstract_town::get_name() const
{
	return m_name;
}

VA(0x00415fc0, 0x244)
std::string t_abstract_town::get_balloon_help() const
{
	return replace_keywords(k_named_object_balloon_help, "%name", m_name, "%type", get_text("name"));
}

VA(0x00416210, 0x30)
int t_abstract_town::get_magic_dampener_bonus() const
{
	t_player* owner = get_owner();

	if (owner != NULL)
		return owner->get_magic_dampener_bonus();
	return has(k_building_magic_dampener) ? 10 : 0;
}

VA(0x00416240, 0x16)
int t_abstract_town::get_nobility_bonus() const
{
	t_hero* hero = get_best_nobility_hero();

	if (hero != NULL)
		return hero->get_skill_power(k_skill_nobility);
	return 0;
}

// A hero who is dead or in a prison does not govern. Of two heroes with the same skill the one with
// the higher priority governs.
VA(0x00416260, 0xc5)
t_hero* t_abstract_town::get_best_nobility_hero() const
{
	int                               best_power = 0;
	int                               best_priority = std::numeric_limits<int>::min();
	t_hero*                           result = NULL;
	std::set<t_hero*>::const_iterator i;

	for (i = m_nobility_heroes.begin(); i != m_nobility_heroes.end(); i++)
	{
		t_hero* hero = *i;

		assert(hero->get_nobility_town().get() == this);
		if (hero->is_dead() || hero->is_imprisoned())
			continue;

		int power = hero->get_skill_power(k_skill_nobility);
		int priority = hero->get_nobility_priority();

		if (power > best_power || (power == best_power && priority > best_priority))
		{
			best_power = power;
			result = hero;
			best_priority = priority;
		}
	}
	return result;
}

VA(0x00416330, 0xbe)
void t_abstract_town::add_hero_to_nobility_list(t_hero* hero)
{
	assert(m_nobility_heroes.find(hero) == m_nobility_heroes.end());
	m_nobility_heroes.insert(hero);
}

VA(0x004163f0, 0xf6)
void t_abstract_town::remove_hero_from_nobility_list(t_hero* hero)
{
	m_nobility_heroes.erase(hero);
}

VA(0x004164f0, 0x5f)
int t_abstract_town::get_highest_nobility_priority() const
{
	int                               result = 0;
	std::set<t_hero*>::const_iterator i;

	for (i = m_nobility_heroes.begin(); i != m_nobility_heroes.end(); i++)
	{
		if ((*i)->get_nobility_priority() > result)
			result = (*i)->get_nobility_priority();
	}
	return result;
}

VA(0x00416550, 0x5f)
int t_abstract_town::get_lowest_nobility_priority() const
{
	int                               result = 0;
	std::set<t_hero*>::const_iterator i;

	for (i = m_nobility_heroes.begin(); i != m_nobility_heroes.end(); i++)
	{
		if ((*i)->get_nobility_priority() < result)
			result = (*i)->get_nobility_priority();
	}
	return result;
}

VA(0x004165b0, 0x45)
bool t_abstract_town::gets_global_grail_effects(t_town_type town_type) const
{
	if (m_type == town_type && has(k_building_grail))
		return true;

	t_player* owner = get_owner();

	if (owner != NULL && owner->gets_global_grail_effects(town_type))
		return true;
	return false;
}

VA(0x00416600, 0x1e0)
bool t_abstract_town::write(std::streambuf& stream) const
{
	get_towndwelling_count(); // Dead in retail (never used): its assert tests the number
	t_owned_adv_object::write(stream);
	put_bitset(stream, m_buildings);
	put_bitset(stream, m_legal_buildings);
	t_creature_array::write(stream);
	write_string16(stream, m_name);
	put(stream, m_name_is_custom);
	put(stream, m_type);
	write_events(stream);
	put<unsigned char>(stream, m_ai_importance);
	return true;
}

VA(0x004167e0, 0x255)
bool t_abstract_town::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	t_owned_adv_object::read(stream, type, version);
	m_buildings = get_bitset<k_town_building_count>(stream);
	m_legal_buildings = get_bitset<k_town_building_count>(stream);
	if (version < k_version_with_patrol)
		t_creature_array::read_version(stream, 0);
	else if (version < k_version_with_creature_array_version)
		t_creature_array::read_version(stream, 1);
	else
		t_creature_array::read(stream);
	read_string16(stream, m_name);
	get_towndwelling_count(); // Dead in retail (never used): its assert tests the number
	if (version < k_version_with_custom_name_flag)
		m_name_is_custom = !m_name.empty();
	else
		m_name_is_custom = get<bool>(stream);
	m_type = get<t_town_type>(stream);
	read_events(stream, version);
	if (version < k_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = get<unsigned char>(stream);
	return true;
}

// Retail bug: whether a timed event could be read is noted but not looked at, so a broken one is
// taken over as it is; the other events end the reading.
VA(0x00416a40, 0xb3e)
bool t_abstract_town::read_events(std::streambuf& stream, int version)
{
	t_town_scriptable_event event_type;
	int                     script_version = 0;

	if (version < k_version_with_events)
		return true;
	if (version > k_version_with_events)
		script_version = get<unsigned short>(stream);
	for (event_type = k_town_event_begin_combat; event_type < k_town_scriptable_event_count; enum_incr(event_type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;
		bool                                    succeeded;

		if (version < k_version_with_event_versions)
			succeeded = read_old_built_in_event(stream, script_version, *event);
		else
			succeeded = event->read(stream, script_version);
		if (!succeeded)
			return false;
		m_built_in_events[event_type] = event;
	}

	std::vector<t_counted_ptr<t_ownable_timed_event> >       timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > triggerable_events;
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  continuous_events;
	int                                                      count = get<unsigned short>(stream);

	timed_events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;
		bool                                 succeeded;

		if (version < k_version_with_event_versions)
			succeeded = read_old_timed_event(stream, script_version, *event);
		else
			succeeded = event->read(stream, script_version);
		timed_events.push_back(event);
		count--;
	}
	count = get<unsigned short>(stream);
	if (version < k_version_with_event_versions)
	{
		// The triggerable and the continuous events stand in one list. The test of the version
		// there is always true: read_old_timed_event asks for script_version in its place. No
		// player can notice it, since the first release already wrote version 19.
		while (count > 0)
		{
			std::string name;

			if (!read_string16(stream, name))
				return false;

			bool is_continuous = get<bool>(stream);
			bool run_only_during_owners_turn = true;

			if (version >= 1)
			{
				run_only_during_owners_turn = get<bool>(stream);
				get<bool>(stream); // whether it has run
			}

			t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

			if (script.get() == NULL)
				return false;
			if (is_continuous)
			{
				t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

				event->set_run_only_during_owners_turn(run_only_during_owners_turn);
				event->set_script(script);
				continuous_events.push_back(event);
			}
			else
			{
				t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

				event->set_name(name);
				event->set_script(script);
				triggerable_events.push_back(event);
			}
			count--;
		}
	}
	else
	{
		triggerable_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

			if (!event->read(stream, script_version))
				return false;
			triggerable_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		continuous_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

			if (!event->read(stream, script_version))
				return false;
			continuous_events.push_back(event);
			count--;
		}
	}
	m_timed_events.swap(timed_events);
	m_triggerable_events.swap(triggerable_events);
	m_continuous_events.swap(continuous_events);
	return true;
}

VA(0x00417700, 0x1f7)
bool t_abstract_town::write_events(std::streambuf& stream) const
{
	int                     i;
	t_town_scriptable_event event_type;
	int                     count;

	put<unsigned short>(stream, t_abstract_script_action::get_version());
	for (event_type = k_town_event_begin_combat; event_type < k_town_scriptable_event_count; enum_incr(event_type))
	{
		if (!m_built_in_events[event_type]->write(stream))
			return false;
	}
	count = m_timed_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_timed_events[i]->write(stream))
			return false;
	}
	count = m_triggerable_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_triggerable_events[i]->write(stream))
			return false;
	}
	count = m_continuous_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_continuous_events[i]->write(stream))
			return false;
	}
	return true;
}

VA(0x00417900, 0x82)
bool t_abstract_town::read_map_data(std::streambuf& stream, t_progress_handler* handler, bool& has_custom_garrison,
                                    bool& has_custom_buildings, bool& has_custom_school_skills,
                                    t_skill_set& allowed_skills, t_skill_set& required_skills)
{
	int version = get<unsigned short>(stream);

	if (version < k_oldest_map_version || version > k_map_version)
		return false;
	return read_map_data(stream, handler, has_custom_garrison, has_custom_buildings, has_custom_school_skills,
	                     allowed_skills, required_skills, version);
}

VA(0x00417990, 0x210)
bool t_abstract_town::read_map_data(std::streambuf& stream, t_progress_handler* handler, bool& has_custom_garrison,
                                    bool& has_custom_buildings, bool& has_custom_school_skills,
                                    t_skill_set& allowed_skills, t_skill_set& required_skills, int version)
{
	if (version < k_oldest_map_version || version > k_map_version)
		return false;
	return read_player_color_from_map(stream, version)
	       && read_name_from_map(stream, version)
	       && read_garrison_from_map(stream, version, has_custom_garrison)
	       && read_buildings_from_map(stream, version, has_custom_buildings)
	       && read_built_in_events_from_map(stream, version)
	       && read_timed_events_from_map(stream, version)
	       && read_triggerable_events_from_map(stream, version)
	       && read_continuous_events_from_map(stream, version)
	       && read_school_skills_from_map(stream, version, has_custom_school_skills, allowed_skills, required_skills)
	       && read_ai_importance_from_map(stream, version);
}

VA(0x00417ba0, 0x61)
bool t_abstract_town::preplacement(t_adventure_map& map, int pass)
{
	return t_creature_array::preplacement(map, pass, map.get_player(get_player_color()));
}

bool t_abstract_town::read_ai_importance_from_map(std::streambuf& stream, int version)
{
	if (version < k_abstract_town_map_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = get<unsigned char>(stream);
	return true;
}

VA(0x00417c10, 0x22b)
bool t_abstract_town::read_buildings_from_map(std::streambuf& stream, int version, bool& is_custom)
{
	if (version < k_abstract_town_map_version_with_buildings)
	{
		is_custom = false;
		m_buildings.reset();
		m_buildings.set(k_building_fort);
		m_legal_buildings.set();
		return true;
	}
	is_custom = get<unsigned char>(stream) != 0;
	if (is_custom)
	{
		m_buildings = get_bitset<k_town_building_count>(stream);
		m_legal_buildings = get_bitset<k_town_building_count>(stream);
	}
	else
	{
		m_buildings.reset();
		m_buildings.set(k_building_fort, get<unsigned char>(stream) != 0);
		m_legal_buildings.set();
	}
	get_towndwelling_count(); // Dead in retail (never used): its assert tests the number
	return true;
}

VA(0x00417e40, 0x125)
bool t_abstract_town::read_built_in_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= k_oldest_map_version);

	t_town_scriptable_event event_type;

	for (event_type = k_town_event_begin_combat; event_type < k_town_scriptable_event_count; enum_incr(event_type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

		if (!event->read_from_map(stream))
			return false;
		m_built_in_events[event_type] = event;
	}
	return true;
}

bool t_abstract_town::read_garrison_from_map(std::streambuf& stream, int version, bool& is_custom)
{
	if (version < k_abstract_town_map_version_with_garrison)
	{
		is_custom = false;
		return true;
	}
	is_custom = get<unsigned char>(stream) != 0;
	return !is_custom || t_creature_array::read_from_map(stream);
}

VA(0x00417f70, 0x103)
bool t_abstract_town::read_name_from_map(std::streambuf& stream, int version)
{
	if (version < k_abstract_town_map_version_with_garrison)
	{
		m_name = std::string();
		m_name_is_custom = false;
		return true;
	}
	if (!read_string16(stream, m_name))
		return false;
	m_name_is_custom = !m_name.empty();
	return true;
}

bool t_abstract_town::read_player_color_from_map(std::streambuf& stream, int version)
{
	t_player_color color;

	if (version >= k_abstract_town_map_version_with_owner)
	{
		color = static_cast<t_player_color>(get<unsigned char>(stream));
		if (color < 0 || color >= k_player_color_count)
			return false;
	}
	else
		color = k_player_gray;
	set_player_color(color);
	return true;
}

VA(0x00418080, 0x266)
bool t_abstract_town::read_timed_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= k_oldest_map_version);
	int                                                count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_ownable_timed_event> > events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_timed_events.swap(events);
	return true;
}

VA(0x004182f0, 0x260)
bool t_abstract_town::read_triggerable_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= k_oldest_map_version);
	int                                                      count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_triggerable_events.swap(events);
	return true;
}

VA(0x00418550, 0x266)
bool t_abstract_town::read_continuous_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= k_oldest_map_version);
	int                                                     count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_ownable_continuous_event> > events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_continuous_events.swap(events);
	return true;
}

bool t_abstract_town::read_school_skills_from_map(std::streambuf& stream, int version, bool& is_custom,
                                                  t_skill_set& allowed_skills, t_skill_set& required_skills)
{
	if (version < k_abstract_town_map_version_with_school_skills)
	{
		is_custom = false;
		return true;
	}
	is_custom = get<bool>(stream);
	if (is_custom && (!allowed_skills.read(stream) || !required_skills.read(stream)))
		return false;
	return true;
}

bool t_abstract_town::is_deleted_by_deletion_marker() const
{
	return false;
}

VA(0x004187c0, 0x30)
void t_abstract_town::destroy()
{
	clear_nobility_heroes();
	t_owned_adv_object::destroy();
}

VA(0x004187f0, 0x71)
void t_abstract_town::set_owner(int player_number)
{
	if (player_number != get_owner_number() && !m_nobility_heroes.empty())
	{
		clear_nobility_heroes();

		t_player* owner = get_owner();

		if (owner != NULL)
			owner->force_garrison_visits();
	}
	t_owned_adv_object::set_owner(player_number);
	visit_town(this);
}

VA(0x00418870, 0x15)
void t_abstract_town::post_change()
{
	t_creature_array::post_change();
	visit_town(this);
}

VA(0x00418890, 0x13)
int t_abstract_town::compute_scouting_range() const
{
	int const k_minimum_scouting_range = 15;
	int       result = t_creature_array::compute_scouting_range();

	if (result <= k_minimum_scouting_range)
		result = k_minimum_scouting_range;
	return result;
}

VA(0x004188b0, 0x19e)
void t_abstract_town::initialize(t_adventure_map& map)
{
	t_owned_adv_object::initialize(map);
	t_creature_array::initialize();
	if (m_name.empty())
		m_name = map.get_random_name(get_model_type());
}

void t_abstract_town::read_postplacement(t_adventure_map& map)
{
	t_adventure_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}
