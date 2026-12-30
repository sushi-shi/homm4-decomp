#include "va.h"

#include "editor_hero.h"

#include <algorithm>
#include <ctype.h>

#include "constructor_failure.h"
#include "default_heroes.h"
#include "editor_army_stack_visitor.h"
#include "enum_operators.h"
#include "hero_class_properties.h"
#include "hero_ids.h"
#include "hero_portrait.h"
#include "map_version.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

extern t_hero_class const k_random_hero_class = k_hero_class_none;

namespace
{
	int const k_gender_count = 2;
	int const k_oldest_version = k_oldest_hero_map_version;
	int const k_version = k_hero_map_version_with_small_bonuses;

	class t_hero_read_failure
	{
	};

	class t_hero_write_failure
	{
	};
}

VA(0x0057ace0, 0x5d)
bool is_valid_hero_biography(std::string const& biography)
{
	if (biography.empty())
		return true;

	std::string::const_iterator const end = biography.end();
	std::string::const_iterator       character = biography.begin();

	while (character != end && isspace(*character))
		++character;
	return character != biography.end();
}

VA(0x0057ad40, 0x55)
bool is_valid_hero_name(std::string const& name)
{
	return is_valid_hero_biography(name);
}

VA(0x0057ada0, 0xe9)
t_editor_hero::t_editor_hero(t_hero_class hero_class, t_gender gender)
	: m_ai_importance(k_ai_importance_normal), m_class(hero_class), m_gender(gender),
	  m_portrait_id(k_random_portrait), m_level(k_hero_level_from_skills), m_bonuses(0)
{
}

VA(0x0057aeb0, 0x1b8)
t_editor_hero::t_editor_hero(t_editor_hero const& other)
	: t_editor_army_stack(other), m_ai_importance(other.m_ai_importance), m_biography(other.m_biography),
	  m_class(other.m_class), m_gender(other.m_gender), m_name(other.m_name), m_portrait_id(other.m_portrait_id),
	  m_level(other.m_level), m_bonuses(other.m_bonuses), m_spells(other.m_spells), m_events(other.m_events)
{
	for (int slot = 0; slot < k_artifact_slot_hero_count; ++slot)
	{
		t_owned_ptr<t_editor_artifact> const& artifact = other.m_artifacts[slot];

		if (artifact.get() != NULL)
			m_artifacts[slot] = artifact->clone();
	}
	if (other.m_skills.get() != NULL)
		m_skills.reset(new t_skill_masteries(*other.m_skills));
}

static bool is_valid_portrait_id(int portrait_id)
{
	return portrait_id == k_random_portrait || (portrait_id >= 0 && portrait_id < get_hero_portrait_count());
}

static int read_portrait_id(std::streambuf& stream)
{
	int result = get<short>(stream);

	if (!is_valid_portrait_id(result))
		throw t_hero_read_failure();
	return result;
}

static bool is_valid_hero_class(int hero_class)
{
	return hero_class == k_hero_class_none || (hero_class >= 0 && hero_class < k_hero_class_basic_count);
}

static t_hero_class read_hero_class(std::streambuf& stream)
{
	int result = get<signed char>(stream);

	if (!is_valid_hero_class(result))
		throw t_hero_read_failure();
	return t_hero_class(result);
}

static bool is_valid_gender(int gender)
{
	return gender == k_gender_unknown || (gender >= 0 && gender < k_gender_count);
}

static t_gender read_gender(std::streambuf& stream)
{
	int result = get<signed char>(stream);

	if (!is_valid_gender(result))
		throw t_hero_read_failure();
	return t_gender(result);
}

// Evidence: the reader at 0x57b070 accepts zero first, then rejects a negative level.
static bool is_valid_level(int level)
{
	return level == k_hero_level_from_skills || (level >= 0 && level <= k_maximum_hero_level);
}

static int read_level(std::streambuf& stream)
{
	int result = get<signed char>(stream);

	if (!is_valid_level(result))
		throw t_hero_read_failure();
	return result;
}

static t_gender get_default_gender(int biography_id)
{
	return get_default_is_male(biography_id) ? k_gender_male : k_gender_female;
}

// Dead in retail (never reached): the version check rejects versions before 8, including
// those that supplied the extra biography ID.
VA(0x0057b070, 0x575)
t_editor_hero::t_editor_hero(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);
		int biography_id;

		if (version < k_oldest_version || version > k_version)
			throw t_hero_read_failure();
		if (version < 1)
			biography_id = get<short>(stream);
		m_portrait_id = read_portrait_id(stream);
		m_class = read_hero_class(stream);
		m_gender = read_gender(stream);
		if (version < 1)
		{
			m_portrait_id = k_random_portrait;
			if (m_class == k_hero_class_none)
				m_class = get_default_hero_class(biography_id);
			if (m_gender == k_gender_unknown)
				m_gender = get_default_gender(biography_id);
		}
		if (version >= k_hero_map_version_with_level)
			m_level = read_level(stream);
		else
			m_level = k_hero_level_from_skills;
		read_bonuses(stream, version);
		read_biography(stream);
		read_name(stream);
		read_skills(stream, version);
		read_spells(stream, version);
		read_artifacts(stream, version);
		if (version >= 1 && !t_editor_army_stack::read(stream))
			throw t_constructor_failure<t_editor_hero>();
		if (version >= k_hero_map_version_with_events)
			t_editor_hero_events(stream, 0).swap(m_events);
		if (version < k_hero_map_version_with_ai_importance)
			m_ai_importance = k_ai_importance_normal;
		else
			m_ai_importance = t_ai_importance(get<unsigned char>(stream));
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_constructor_failure<t_editor_hero>();
	}
	catch (t_hero_read_failure const&)
	{
		throw t_constructor_failure<t_editor_hero>();
	}
	catch (t_editor_hero_events::t_read_failure const&)
	{
		throw t_constructor_failure<t_editor_hero>();
	}
}

void t_editor_hero::accept(t_editor_army_stack_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_hero::accept(t_editor_army_stack_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x0057b750, 0x6c)
std::auto_ptr<t_editor_army_stack> t_editor_hero::clone() const
{
	return std::auto_ptr<t_editor_army_stack>(new t_editor_hero(*this));
}

VA(0x0057b7c0, 0x3b)
void t_editor_hero::export_text(std::ostream& stream) const
{
	if (!m_name.empty())
		::export_text(stream, m_name);
	if (!m_biography.empty())
		::export_text(stream, m_biography);
	m_events.export_text(stream);
}

VA(0x0057b800, 0x26)
bool t_editor_hero::has_text() const
{
	return !m_name.empty() || !m_biography.empty() || m_events.has_text();
}

VA(0x0057b830, 0x102)
void t_editor_hero::import_text(std::istream& stream)
{
	try
	{
		if (!m_name.empty())
			::import_text(stream).swap(m_name);
		if (!m_biography.empty())
			::import_text(stream).swap(m_biography);
		m_events.import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_hero, t_typed_import_text_error<t_editor_army_stack, t_import_text_error> >();
	}
}

VA(0x0057bc20, 0x54)
void t_editor_hero::get_alignments(std::bitset<k_town_type_count>& result) const
{
	if (m_class == k_hero_class_none)
	{
		result.set();
		return;
	}
	result.reset();
	result.set(get_alignment(m_class));
}

VA(0x0057bc80, 0x164)
bool t_editor_hero::read(std::streambuf& stream)
{
	try
	{
		t_editor_hero hero(stream);

		swap(hero);
	}
	catch (t_constructor_failure<t_editor_hero> const&)
	{
		return false;
	}
	return true;
}

VA(0x0057bdf0, 0x54)
void t_editor_hero::set_skills(std::auto_ptr<t_skill_masteries> skills)
{
	m_skills = skills;
}

VA(0x0057be50, 0x113)
void t_editor_hero::swap(t_editor_hero& other)
{
	t_editor_army_stack::swap(other);
	m_biography.swap(other.m_biography);
	std::swap(m_class, other.m_class);
	std::swap(m_gender, other.m_gender);
	m_name.swap(other.m_name);
	std::swap(m_portrait_id, other.m_portrait_id);
	std::swap(m_level, other.m_level);
	std::swap_ranges(m_bonuses.begin(), m_bonuses.end(), other.m_bonuses.begin());
	for (int slot = 0; slot < k_artifact_slot_hero_count; ++slot)
		m_artifacts[slot].swap(other.m_artifacts[slot]);
	m_skills.swap(other.m_skills);
	std::swap(m_spells, other.m_spells);
	m_events.swap(other.m_events);
	std::swap(m_ai_importance, other.m_ai_importance);
}

// A hero in the file. The numbers in front are the bytes:
//
//   0         2          4       5        6       7        8         9       10             11
//   +---------+----------+-------+--------+-------+--------+---------+-------+--------------+---
//   | version | portrait | class | gender | level | attack | defense | speed | spell points | ...
//   +---------+----------+-------+--------+-------+--------+---------+-------+--------------+---
//                                                  \______________ bonuses ______________/
//
//   ... biography, name, [a byte for the mastery of each skill], spells, for each slot
//   [its artifact], the artifacts of the stack, events, a byte for the AI importance
//
// What stands in brackets has a byte in front that says whether it is there.
VA(0x0057bf70, 0x2bb)
bool t_editor_hero::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<short>(stream, m_portrait_id);
		put<signed char>(stream, m_class);
		put<signed char>(stream, m_gender);
		put<signed char>(stream, m_level);
		write_bonuses(stream);
		stream << m_biography;
		stream << m_name;
		write_skills(stream);
		write_spells(stream);
		write_artifacts(stream);
		if (!t_editor_army_stack::write(stream))
			return false;
		if (!m_events.write(stream))
			return false;
		put<unsigned char>(stream, m_ai_importance);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	catch (t_hero_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x0057c230, 0x7)
t_editor_hero_events& t_editor_hero::get_events()
{
	return m_events;
}

t_editor_hero_events const& t_editor_hero::get_events() const
{
	return m_events;
}

void t_editor_hero::read_artifacts(std::streambuf& stream, int version)
{
	if (version < k_hero_map_version_with_artifacts)
		return;
	for (int slot = 0; slot < k_artifact_slot_hero_count; ++slot)
	{
		if (get<bool>(stream))
		{
			t_owned_ptr<t_editor_artifact>& artifact = m_artifacts[slot];

			artifact = read_artifact(stream);
			if (artifact.get() == NULL)
				throw t_hero_read_failure();
		}
	}
}

void t_editor_hero::read_biography(std::streambuf& stream)
{
	if (!read_string16(stream, m_biography))
		throw t_streambuf_read_failure();
	if (!is_valid_hero_biography(m_biography))
		throw t_hero_read_failure();
}

static bool is_valid_bonus(int bonus)
{
	return bonus >= 0 && bonus <= k_maximum_hero_bonus;
}

static int read_bonus(std::streambuf& stream)
{
	int result = get<unsigned char>(stream);

	if (!is_valid_bonus(result))
		throw t_hero_read_failure();
	return result;
}

static int read_old_bonus(std::streambuf& stream, int maximum)
{
	int result = get<unsigned short>(stream);

	if (result < 0 || result > maximum)
		throw t_hero_read_failure();
	return result;
}

VA(0x0057c240, 0x273)
void t_editor_hero::read_bonuses(std::streambuf& stream, int version)
{
	if (version < k_hero_map_version_with_level)
	{
		std::fill(m_bonuses.begin(), m_bonuses.end(), 0);
		return;
	}
	if (version >= k_hero_map_version_with_small_bonuses)
	{
		m_bonuses[k_bonus_attack] = read_bonus(stream);
		m_bonuses[k_bonus_defense] = read_bonus(stream);
	}
	else
	{
		int const k_old_maximum_attack_bonus = 999;
		int const k_old_maximum_defense_bonus = 9999;

		m_bonuses[k_bonus_attack] = read_old_bonus(stream, k_old_maximum_attack_bonus);
		if (m_bonuses[k_bonus_attack] > k_maximum_hero_bonus)
			m_bonuses[k_bonus_attack] = k_maximum_hero_bonus;
		m_bonuses[k_bonus_defense] = read_old_bonus(stream, k_old_maximum_defense_bonus);
		if (m_bonuses[k_bonus_defense] > k_maximum_hero_bonus)
			m_bonuses[k_bonus_defense] = k_maximum_hero_bonus;
	}
	m_bonuses[k_bonus_speed] = read_bonus(stream);
	m_bonuses[k_bonus_spell_points] = read_bonus(stream);
}

void t_editor_hero::read_name(std::streambuf& stream)
{
	if (!read_string16(stream, m_name))
		throw t_streambuf_read_failure();
	if (!is_valid_hero_name(m_name))
		throw t_hero_read_failure();
}

VA(0x0057c4c0, 0x159)
void t_editor_hero::read_skills(std::streambuf& stream, int version)
{
	if (version < k_hero_map_version_with_skills || !get<bool>(stream))
		return;
	m_skills.reset(new t_skill_masteries);

	t_skill_masteries::iterator const end = m_skills->end();

	for (t_skill_masteries::iterator mastery = m_skills->begin(); mastery != end; ++mastery)
	{
		*mastery = t_skill_mastery(get<signed char>(stream));
		if (*mastery != k_mastery_none && (*mastery < 0 || *mastery >= k_skill_mastery_count))
			throw t_hero_read_failure();
	}
}

void t_editor_hero::read_spells(std::streambuf& stream, int version)
{
	if (version >= k_hero_map_version_with_spells && !::read(stream, m_spells))
		throw t_hero_read_failure();
}

VA(0x0057c620, 0xa)
void t_editor_hero::set_ai_importance(t_ai_importance ai_importance)
{
	m_ai_importance = ai_importance;
}

VA(0x0057c630, 0xac)
void t_editor_hero::write_artifacts(std::streambuf& stream) const
{
	for (int slot = 0; slot < k_artifact_slot_hero_count; ++slot)
	{
		if (m_artifacts[slot].get() != NULL)
		{
			put<bool>(stream, true);
			if (!write_artifact(stream, *m_artifacts[slot]))
				throw t_hero_write_failure();
		}
		else
			put<bool>(stream, false);
	}
}

void t_editor_hero::write_bonuses(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_bonuses[k_bonus_attack]);
	put<unsigned char>(stream, m_bonuses[k_bonus_defense]);
	put<unsigned char>(stream, m_bonuses[k_bonus_speed]);
	put<unsigned char>(stream, m_bonuses[k_bonus_spell_points]);
}

// Chosen for the match, not proven: the end iterator stands first in the loop test.
void t_editor_hero::write_skills(std::streambuf& stream) const
{
	if (m_skills.get() != NULL)
	{
		put<bool>(stream, true);

		t_skill_masteries::const_iterator const end = m_skills->end();

		for (t_skill_masteries::const_iterator mastery = m_skills->begin(); end != mastery; ++mastery)
			put<signed char>(stream, *mastery);
	}
	else
		put<bool>(stream, false);
}

void t_editor_hero::write_spells(std::streambuf& stream) const
{
	if (!::write(stream, m_spells))
		throw t_hero_write_failure();
}

VA(0x0057c6e0, 0x142)
t_editor_hero& t_editor_hero::operator=(t_editor_hero const& other)
{
	t_editor_hero hero(other);

	swap(hero);
	return *this;
}

VA(0x0057c830, 0x1ac)
bool operator==(t_editor_hero const& left, t_editor_hero const& right)
{
	if (!(static_cast<t_editor_army_stack const&>(left) == static_cast<t_editor_army_stack const&>(right))
	    || left.m_biography != right.m_biography
	    || left.m_class != right.m_class
	    || left.m_gender != right.m_gender
	    || left.m_name != right.m_name
	    || left.m_portrait_id != right.m_portrait_id
	    || left.m_level != right.m_level
	    || left.m_bonuses != right.m_bonuses
	    || left.m_spells != right.m_spells
	    || left.m_events != right.m_events
	    || left.m_ai_importance != right.m_ai_importance)
		return false;
	for (int slot = 0; slot < k_artifact_slot_hero_count; ++slot)
	{
		t_editor_artifact const* left_artifact = left.m_artifacts[slot].get();
		t_editor_artifact const* right_artifact = right.m_artifacts[slot].get();

		if ((left_artifact != NULL) != (right_artifact != NULL))
			return false;
		if (left_artifact != NULL && !(*left_artifact == *right_artifact))
			return false;
	}
	if ((left.m_skills.get() != NULL) != (right.m_skills.get() != NULL))
		return false;
	if (left.m_skills.get() == NULL)
		return true;
	return *left.m_skills == *right.m_skills;
}

VA(0x0057c9e0, 0xed)
std::vector<t_skill> get_skills(t_skill_masteries const& masteries)
{
	std::vector<t_skill> result;

	for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
		if (masteries[skill] != k_mastery_none)
			result.push_back(t_skill(skill, masteries[skill]));
	return result;
}

VA(0x0057cad0, 0xee)
t_hero_class get_hero_class(t_hero_class hero_class, t_skill_masteries const* masteries)
{
	if (hero_class == k_hero_class_none)
		return hero_class;
	if (masteries == NULL)
		return hero_class;

	std::vector<t_skill> skills = get_skills(*masteries);
	t_hero_class         best_class = get_best_class(skills);

	if (best_class != hero_class)
	{
		if (best_class < k_hero_class_basic_count)
			return hero_class;
		int const weight = get_class_weight(hero_class, skills);

		if (get_class_weight(best_class, skills) <= weight)
			return hero_class;
	}
	return best_class;
}
