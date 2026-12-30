#include "precompiled.h"

#include "carryover_data.h"

#include <algorithm>

#include "enum_operators.h"
#include "hero_class_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

namespace
{
	short const k_artifact_version = 0;
	int const   k_hero_version_with_player_color = 3;
	int const   k_hero_version = k_hero_version_with_player_color;
	int const   k_version_with_scenario_scores = 3;
	int const   k_version_with_days = 4;           // of each scenario
	int const   k_version_with_artifact_owner = 5; // the color of the player who had it
	int const   k_version = k_version_with_artifact_owner;

	VA(0x005ba530, 0x20)
	int get_power(t_hero_carryover_data const& hero)
	{
		int          result = 0;
		t_skill_type skill;

		for (skill = static_cast<t_skill_type>(0); skill < k_skill_type_count; enum_incr(skill))
			result += hero.get_mastery(skill) + 1;
		return result;
	}

	struct t_sort_by_power
	{
		bool operator()(t_counted_ptr<t_hero_carryover_data> const& left,
		                t_counted_ptr<t_hero_carryover_data> const& right)
		{
			return get_power(*left) < get_power(*right);
		}
	};

	inline unsigned int compute_parent_index(unsigned int index)
	{
		return (index + 1) / 2 - 1;
	}

	inline unsigned int compute_child_index(unsigned int index)
	{
		return index * 2 + 1;
	}

	template <class t_iterator, class t_predicate>
	void up_heap(t_iterator begin, t_iterator iter, t_predicate predicate)
	{
		assert(begin <= iter);

		unsigned int index = iter - begin;

		while (index > 0)
		{
			unsigned int parent_index = compute_parent_index(index);
			t_iterator   parent = begin + parent_index;

			if (!predicate(*parent, *iter))
				break;
			std::iter_swap(parent, iter);
			index = parent_index;
			iter = parent;
		}
	}

	template <class t_iterator, class t_predicate>
	void down_heap(t_iterator begin, t_iterator end, t_iterator iter, t_predicate predicate)
	{
		assert(begin <= iter && iter < end);

		unsigned int size = end - begin;
		unsigned int index = iter - begin;

		while (true)
		{
			unsigned int left_index = compute_child_index(index);

			if (left_index >= size)
				break;

			unsigned int right_index = left_index + 1;
			t_iterator   left = begin + left_index;
			unsigned int child_index;
			t_iterator   child;

			if (right_index >= size)
			{
				child_index = left_index;
				child = left;
			}
			else
			{
				t_iterator right = begin + right_index;

				if (predicate(*left, *right))
				{
					child_index = right_index;
					child = right;
				}
				else
				{
					child_index = left_index;
					child = left;
				}
			}
			if (!predicate(*iter, *child))
				break;
			std::iter_swap(child, iter);
			index = child_index;
			iter = child;
		}
	}

	// Puts the element at `iter` where it belongs in the heap.
	template <class t_iterator, class t_predicate>
	void adjust_heap(t_iterator begin, t_iterator end, t_iterator iter, t_predicate predicate)
	{
		assert(begin <= iter && iter < end);

		unsigned int index = iter - begin;

		if (index > 0 && predicate(begin[compute_parent_index(index)], *iter))
			up_heap(begin, iter, predicate);
		else
			down_heap(begin, end, iter, predicate);
	}

	// Moves the element to the end, outside of the heap that is left.
	template <class t_iterator, class t_predicate>
	void pop_heap_element(t_iterator begin, t_iterator end, t_iterator iter, t_predicate predicate)
	{
		assert(begin <= iter && iter < end);
		end--;
		if (iter == end)
			return;
		std::iter_swap(iter, end);
		adjust_heap(begin, end, iter, predicate);
	}

	bool read_hero_pool(std::streambuf& stream, std::vector< t_counted_ptr<t_hero_carryover_data> >& pool, int forced_version)
	{
		int count = get<unsigned short>(stream);

		pool.reserve(pool.size() + count);
		while (count > 0)
		{
			t_counted_ptr<t_hero_carryover_data> hero = new t_hero_carryover_data;

			if (!hero->read(stream, forced_version))
				return false;
			pool.push_back(hero);
			count--;
		}
		return true;
	}

	bool write_hero_pool(std::streambuf& stream, std::vector< t_counted_ptr<t_hero_carryover_data> > const& pool)
	{
		put<unsigned short>(stream, pool.size());

		std::vector< t_counted_ptr<t_hero_carryover_data> >::const_iterator i = pool.begin();
		std::vector< t_counted_ptr<t_hero_carryover_data> >::const_iterator end = pool.end();

		for (; i != end; i++)
		{
			if (!(*i)->write(stream))
				return false;
		}
		return true;
	}

	VA(0x005ba550, 0x9a)
	void add_hero_to_pool(std::vector< t_counted_ptr<t_hero_carryover_data> >& pool, t_counted_ptr<t_hero_carryover_data> hero)
	{
		assert(hero.get() != NULL);
		pool.push_back(hero);
		std::push_heap(pool.begin(), pool.end(), t_sort_by_power());
	}

	VA(0x005ba5f0, 0x130)
	t_counted_ptr<t_hero_carryover_data> retrieve_most_powerful_hero_from_pool(std::vector< t_counted_ptr<t_hero_carryover_data> >& pool)
	{
		if (pool.empty())
			return t_counted_ptr<t_hero_carryover_data>();
		std::pop_heap(pool.begin(), pool.end(), t_sort_by_power());

		t_counted_ptr<t_hero_carryover_data> hero = pool.back();

		pool.pop_back();
		return hero;
	}

	VA(0x005ba720, 0x177)
	t_counted_ptr<t_hero_carryover_data> retrieve_named_hero_from_pool(std::string const& name, std::vector< t_counted_ptr<t_hero_carryover_data> >& pool)
	{
		std::vector< t_counted_ptr<t_hero_carryover_data> >::iterator i = pool.begin();
		std::vector< t_counted_ptr<t_hero_carryover_data> >::iterator end = pool.end();

		for (; true; i++)
		{
			if (i == end)
				return t_counted_ptr<t_hero_carryover_data>();

			t_hero_carryover_data const& hero = **i;

			if (hero.is_named_by_map() && string_insensitive_compare(hero.get_name(), name) == 0)
				break;
		}
		pop_heap_element(pool.begin(), end, i, t_sort_by_power());

		t_counted_ptr<t_hero_carryover_data> hero = pool.back();

		pool.pop_back();
		return hero;
	}

	VA(0x005ba8a0, 0x2ec)
	std::vector< t_counted_ptr<t_hero_carryover_data> > copy(std::vector< t_counted_ptr<t_hero_carryover_data> > const& source)
	{
		std::vector< t_counted_ptr<t_hero_carryover_data> > result;

		result.reserve(source.size());

		std::vector< t_counted_ptr<t_hero_carryover_data> >::const_iterator i = source.begin();
		std::vector< t_counted_ptr<t_hero_carryover_data> >::const_iterator end = source.end();

		for (; i != end; i++)
			result.push_back(new t_hero_carryover_data(**i));
		return result;
	}
}

VA(0x005bae00, 0x12d)
t_hero_carryover_data::t_hero_carryover_data()
	: m_alignment(k_town_none), m_biography_id(0), m_experience(0), m_hero_class(k_hero_class_none), m_is_male(true),
	  m_named_by_map(false), m_player_color(k_player_gray), m_portrait_id(0)
{
	std::fill(m_bonuses, m_bonuses + k_stat_type_count, 0);
	std::fill(m_skills, m_skills + k_skill_type_count, k_mastery_none);
}

// Reads a hero who goes on into a later map of a campaign. Version 1 brings whether the hero
// looks like a spellcaster (before that the class decides), version 2 the bonuses to the
// statistics and version 3 the colour of the player. The version in the data is always read
// and checked, but one that the caller gives counts instead of it: data of the campaign in its
// version 1 asks for 1. An alignment, a class or a level of a skill out of range refuses it.
VA(0x005baf30, 0x635)
bool t_hero_carryover_data::read(std::streambuf& stream, int forced_version)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_hero_version)
		return false;
	if (forced_version >= 0)
		version = forced_version;
	m_alignment = static_cast<t_town_type>(get<signed char>(stream));
	if (m_alignment < 0 || m_alignment >= k_town_type_count)
		return false;

	t_artifact_slot slot;

	for (slot = static_cast<t_artifact_slot>(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		if (!m_artifacts[slot].read(stream))
			return false;
	}

	int                     count = get<unsigned short>(stream);
	std::vector<t_artifact> backpack;

	backpack.reserve(count);
	while (count > 0)
	{
		t_artifact artifact;

		if (!artifact.read(stream))
			return false;
		backpack.push_back(artifact);
		count--;
	}
	m_backpack.swap(backpack);
	if (!read_string16(stream, m_biography))
		return false;
	m_biography_id = get<short>(stream);
	m_experience = get<unsigned long>(stream);
	m_hero_class = static_cast<t_hero_class>(get<unsigned char>(stream));
	if (m_hero_class < 0 || m_hero_class >= k_hero_class_count)
		return false;
	m_is_male = get<signed char>(stream) != 0;
	if (!read_string16(stream, m_name))
		return false;
	m_named_by_map = get<signed char>(stream) != 0;
	m_portrait_id = get<unsigned short>(stream);
	if (version >= 1)
		m_use_spellcaster_model = get<bool>(stream);
	else
		m_use_spellcaster_model = is_spellcaster(m_hero_class);

	t_skill_type skill;

	for (skill = static_cast<t_skill_type>(0); skill < k_skill_type_count; enum_incr(skill))
	{
		t_skill_mastery mastery = static_cast<t_skill_mastery>(get<signed char>(stream));

		if (mastery < k_mastery_none || mastery >= k_skill_mastery_count)
			return false;
		else
			m_skills[skill] = mastery;
	}
	if (!::read(stream, m_spellbook))
		return false;
	if (version >= 2)
	{
		t_stat_type stat;

		for (stat = static_cast<t_stat_type>(0); stat < k_stat_type_count; enum_incr(stat))
			m_bonuses[stat] = get<long>(stream);
	}
	else
		std::fill(m_bonuses, m_bonuses + k_stat_type_count, 0);
	if (version >= k_hero_version_with_player_color)
		m_player_color = static_cast<t_player_color>(get<unsigned char>(stream));
	else
		m_player_color = k_player_none;
	return true;
}

VA(0x005bb570, 0x414)
bool t_hero_carryover_data::write(std::streambuf& stream) const
{
	t_artifact_slot                         slot;
	t_skill_type                            skill;
	t_stat_type                             stat;
	std::vector<t_artifact>::const_iterator artifact;
	std::vector<t_artifact>::const_iterator end;

	put<unsigned short>(stream, k_hero_version);
	put<signed char>(stream, m_alignment);
	for (slot = static_cast<t_artifact_slot>(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		if (!m_artifacts[slot].write(stream))
			return false;
	}
	put<unsigned short>(stream, m_backpack.size());
	end = m_backpack.end();
	for (artifact = m_backpack.begin(); artifact != end; artifact++)
	{
		if (!artifact->write(stream))
			return false;
	}
	if (!write_string16(stream, m_biography))
		return false;
	put<short>(stream, m_biography_id);
	put<unsigned long>(stream, m_experience);
	put<unsigned char>(stream, m_hero_class);
	put<signed char>(stream, m_is_male);
	if (!write_string16(stream, m_name))
		return false;
	put<signed char>(stream, m_named_by_map);
	put<unsigned short>(stream, m_portrait_id);
	put(stream, m_use_spellcaster_model);
	for (skill = static_cast<t_skill_type>(0); skill < k_skill_type_count; enum_incr(skill))
		put<signed char>(stream, m_skills[skill]);
	if (!::write(stream, m_spellbook))
		return false;
	for (stat = static_cast<t_stat_type>(0); stat < k_stat_type_count; enum_incr(stat))
		put<long>(stream, m_bonuses[stat]);
	put<unsigned char>(stream, m_player_color);
	return true;
}

t_carryover_artifact::t_carryover_artifact()
	: m_player_color(k_player_gray)
{
}

t_carryover_artifact::t_carryover_artifact(t_artifact const& artifact, t_player_color player_color)
	: t_artifact(artifact), m_player_color(player_color)
{
}

VA(0x005bb990, 0x4)
t_player_color t_carryover_artifact::get_player_color() const
{
	return m_player_color;
}

bool t_carryover_artifact::read(std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_artifact_version)
		return false;
	m_player_color = static_cast<t_player_color>(get<unsigned char>(stream));
	return t_artifact::read(stream);
}

bool t_carryover_artifact::write(std::streambuf& stream) const
{
	put(stream, k_artifact_version);
	put<unsigned char>(stream, m_player_color);
	return t_artifact::write(stream);
}

VA(0x005bb9a0, 0x277)
t_carryover_data::t_carryover_data(t_carryover_data const& other)
	: m_scenario_scores(other.m_scenario_scores)
{
	t_player_color color;

	std::copy(other.m_artifacts, other.m_artifacts + k_artifact_type_count, m_artifacts);
	for (color = static_cast<t_player_color>(0); color < k_max_players; enum_incr(color))
		copy(other.m_heroes[color]).swap(m_heroes[color]);
	copy(other.m_human_heroes).swap(m_human_heroes);
}

VA(0x005bbc20, 0x79)
void t_carryover_data::add(t_counted_ptr<t_hero_carryover_data> hero, t_player_color color)
{
	assert(color >= 0 && color < k_max_players);
	add_hero_to_pool(m_heroes[color], hero);
}

VA(0x005bbca0, 0x71)
void t_carryover_data::add_for_human(t_counted_ptr<t_hero_carryover_data> hero)
{
	add_hero_to_pool(m_human_heroes, hero);
}

void t_carryover_data::add(t_carryover_artifact const& artifact)
{
	m_artifacts[artifact.get_icon()].push_back(artifact);
}

VA(0x005bbd20, 0x183)
void t_carryover_data::add(t_artifact const& artifact, t_player_color color)
{
	add(t_carryover_artifact(artifact, color));
}

VA(0x005bbeb0, 0x150)
bool t_carryover_data::read(std::streambuf& stream)
{
	for (unsigned int i = 0; i < k_artifact_type_count; i++)
		m_artifacts[i].clear();
	m_scenario_scores.clear();
	for (t_player_color color = static_cast<t_player_color>(0); color < k_max_players; enum_incr(color))
		m_heroes[color].clear();
	m_human_heroes.clear();
	return append(stream);
}

// Retail bug: the heroes of a second campaign are put behind those of the first, and the two heaps
// together are no heap. retrieve_most_powerful_hero then may give a weaker hero than it could. The
// two campaigns of the game that take heroes from others ask for each of them by name.
VA(0x005bc000, 0x548)
bool t_carryover_data::append(std::streambuf& stream)
{
	int            version = get<unsigned short>(stream);
	int            count;
	int            hero_version;
	t_player_color color;

	if (version < 0 || version > k_version)
		return false;
	count = get<unsigned short>(stream);
	while (count > 0)
	{
		t_carryover_artifact artifact;

		if (version >= k_version_with_artifact_owner)
		{
			if (!artifact.read(stream))
				return false;
		}
		else
		{
			t_artifact old_artifact;

			if (!old_artifact.read(stream))
				return false;
			artifact = old_artifact;
		}
		m_artifacts[artifact.get_icon()].push_back(artifact);
		count--;
	}
	hero_version = -1;
	if (version == 1)
		hero_version = 1;
	for (color = static_cast<t_player_color>(0); color < k_max_players; enum_incr(color))
	{
		if (!read_hero_pool(stream, m_heroes[color], hero_version))
			return false;
	}
	if (!read_hero_pool(stream, m_human_heroes, hero_version))
		return false;
	if (version >= k_version_with_scenario_scores)
	{
		int count = get<unsigned short>(stream);

		m_scenario_scores.reserve(m_scenario_scores.size() + count);
		while (count > 0)
		{
			t_scenario_score score;

			score.score = get<long>(stream);
			if (version >= k_version_with_days)
				score.days = get<long>(stream);
			else
				score.days = 0;
			m_scenario_scores.push_back(score);
			count--;
		}
	}
	return true;
}

// Retail bug: where the player chooses the color, distribute_human_heroes has moved the heroes to
// those of their color before, and this looks only at the others. So the artifacts of a hero who
// does not come along stay with that hero, and nobody else on the map gets them.
VA(0x005bc780, 0x395)
void t_carryover_data::take_artifacts_from_heroes(t_artifact_set const& artifacts)
{
	std::vector< t_counted_ptr<t_hero_carryover_data> >::iterator i;

	for (i = m_human_heroes.begin(); i != m_human_heroes.end(); i++)
	{
		t_counted_ptr<t_hero_carryover_data> hero = *i;
		t_artifact_slot                      slot;

		for (slot = static_cast<t_artifact_slot>(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_artifact const& artifact = hero->get_artifact(slot);
			t_artifact_type   type = artifact.get_icon();

			if (type >= 0 && artifacts[type])
			{
				m_artifacts[type].push_back(t_carryover_artifact(artifact, hero->get_player_color()));
				hero->set_artifact(slot, t_artifact());
			}
		}

		std::vector<t_artifact> backpack = hero->get_backpack();
		bool                    changed = false;
		int                     index = 0;

		while (index < backpack.size())
		{
			t_artifact const& artifact = backpack[index];
			t_artifact_type   type = artifact.get_icon();

			if (type >= 0 && artifacts[type])
			{
				m_artifacts[type].push_back(t_carryover_artifact(artifact, hero->get_player_color()));
				backpack.erase(backpack.begin() + index);
				changed = true;
			}
			else
				index++;
		}
		if (changed)
			hero->set_backpack(backpack);
	}
}

VA(0x005bcb20, 0x245)
std::vector<t_carryover_artifact> t_carryover_data::retrieve_artifacts(t_artifact_set const& artifacts)
{
	t_artifact_type type;
	int             count = 0;

	for (type = static_cast<t_artifact_type>(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!artifacts[type])
			continue;
		count += m_artifacts[type].size();
	}

	std::vector<t_carryover_artifact> result;

	result.reserve(count);
	for (type = static_cast<t_artifact_type>(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!artifacts[type])
			continue;

		std::vector<t_carryover_artifact>& list = m_artifacts[type];

		std::copy(list.begin(), list.end(), std::back_inserter(result));
		std::vector<t_carryover_artifact>().swap(list);
	}
	return result;
}

VA(0x005bcd70, 0x2d)
t_counted_ptr<t_hero_carryover_data> t_carryover_data::retrieve_most_powerful_hero(t_player_color color)
{
	assert(color >= 0 && color < k_max_players);
	return retrieve_most_powerful_hero_from_pool(m_heroes[color]);
}

VA(0x005bcda0, 0x25)
t_counted_ptr<t_hero_carryover_data> t_carryover_data::retrieve_most_powerful_hero_for_human()
{
	return retrieve_most_powerful_hero_from_pool(m_human_heroes);
}

VA(0x005bcdd0, 0x185)
t_counted_ptr<t_hero_carryover_data> t_carryover_data::retrieve_named_hero(std::string const& name)
{
	t_counted_ptr<t_hero_carryover_data> hero = retrieve_named_hero_from_pool(name, m_human_heroes);
	t_player_color                       color;

	if (hero.get() != NULL)
		return hero;
	for (color = static_cast<t_player_color>(0); color < k_max_players; enum_incr(color))
	{
		hero = retrieve_named_hero_from_pool(name, m_heroes[color]);
		if (hero.get() != NULL)
			return hero;
	}
	return hero;
}

// With the bytes of each part:
//
//     2         2       their data    for each of the 6 colors, and then for the people
//     +---------+-------+-----------+-------+--------+-----
//     | version | count | artifacts | count | heroes | ...   and at the end: count, scores
//     +---------+-------+-----------+-------+--------+-----
//                                     2       their data                      2      8 each
VA(0x005bcf60, 0x303)
bool t_carryover_data::write(std::streambuf& stream, bool with_scores) const
{
	put<unsigned short>(stream, k_version);

	int             count = 0;
	t_artifact_type type;
	t_player_color  color;

	for (type = static_cast<t_artifact_type>(0); type < k_artifact_type_count; enum_incr(type))
		count += m_artifacts[type].size();
	put<unsigned short>(stream, count);
	for (type = static_cast<t_artifact_type>(0); type < k_artifact_type_count; enum_incr(type))
	{
		std::vector<t_carryover_artifact> const&          list = m_artifacts[type];
		std::vector<t_carryover_artifact>::const_iterator artifact;
		std::vector<t_carryover_artifact>::const_iterator end = list.end();

		for (artifact = list.begin(); artifact != end; artifact++)
		{
			if (!artifact->write(stream))
				return false;
		}
	}
	for (color = static_cast<t_player_color>(0); color < k_max_players; enum_incr(color))
	{
		if (!write_hero_pool(stream, m_heroes[color]))
			return false;
	}
	if (!write_hero_pool(stream, m_human_heroes))
		return false;
	if (with_scores)
	{
		std::vector<t_scenario_score>::const_iterator score;
		std::vector<t_scenario_score>::const_iterator end;

		put<unsigned short>(stream, m_scenario_scores.size());
		end = m_scenario_scores.end();
		for (score = m_scenario_scores.begin(); score != end; score++)
		{
			put<long>(stream, score->score);
			put<long>(stream, score->days);
		}
	}
	else
		put<unsigned short>(stream, 0);
	return true;
}

VA(0x005bd270, 0xf)
bool t_carryover_data::write(std::streambuf& stream) const
{
	return write(stream, true);
}

VA(0x005bd280, 0xf)
bool t_carryover_data::write_without_scores(std::streambuf& stream) const
{
	return write(stream, false);
}

// Gives the heroes of the people to the colors that had them, for a campaign where the player
// chooses the color.
//
// Retail bug: they go to the end of the heap of their color and are not sorted into it, as in
// append.
VA(0x005bd290, 0xef)
void t_carryover_data::distribute_human_heroes()
{
	int i = 0;

	while (i < m_human_heroes.size())
	{
		t_player_color color = m_human_heroes[i]->get_player_color();

		if (color >= 0 && color < k_max_players)
		{
			m_heroes[color].push_back(m_human_heroes[i]);
			m_human_heroes.erase(m_human_heroes.begin() + i);
		}
		else
			i++;
	}
}
