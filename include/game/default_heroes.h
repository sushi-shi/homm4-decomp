// The heroes that the game has for every class: their names, faces and stories.
#ifndef DEFAULT_HEROES_H
#define DEFAULT_HEROES_H

#include <assert.h>

#include <streambuf>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "bool_array.h"
#include "hero_class.h"

struct t_default_hero
{
	std::string  biography;
	i32          biography_id; // the place in the table, -1 for a hero of the map
	t_hero_class hero_class;
	bool         is_male;
	std::string  name;
	i32          portrait_id;
	// Two models of its own. If there is no such file, the hero looks like the others of its town.
	std::string  model_name;        // on the map and in combat
	std::string  ranged_model_name; // in combat, if the hero shoots
};

// How often a map has used each hero already.
class t_default_hero_list
{
public:
	t_default_hero_list();

	t_default_hero              get_generic(i32 portrait_id) const; // the same face with the name that was used least
	std::vector<t_default_hero> get_unused(t_hero_class hero_class, bool is_male) const;
	bool                        is_portrait_used(i32 portrait_id) const
	{
		assert(portrait_id >= 0 && portrait_id < m_portrait_count.size());
		return m_portrait_count[portrait_id] > 0;
	}
	void discard(i32 biography_id, i32 portrait_id) // the hero is free again
	{
		m_portrait_count[portrait_id]--;
		m_biography_count[biography_id]--;
	}
	bool read(std::streambuf& stream);
	void set_allowed_portrait_list(t_bool_array const& allowed)
	{
		m_allowed_portraits = allowed;
	}
	void use(i32 biography_id, i32 portrait_id)
	{
		m_portrait_count[portrait_id]++;
		m_biography_count[biography_id]++;
	}
	bool write(std::streambuf& stream) const;

private:
	std::vector<i32> m_portrait_count;
	std::vector<i32> m_biography_count;
	t_bool_array     m_allowed_portraits;
};

std::string    get_default_biography(i32 biography_id);
i32            get_default_biography_id_from_portrait_id(i32 portrait_id);
t_default_hero get_default_hero(i32 biography_id);
t_hero_class   get_default_hero_class(i32 biography_id);
bool           get_default_is_male(i32 biography_id);
std::string    get_default_name(i32 biography_id);
i32            get_default_portrait_id(i32 biography_id);
bool           hero_allowed_by_default(i32 portrait_id);

#endif
