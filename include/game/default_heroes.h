// The heroes that the game has for every class: their names, faces and stories.
//
// Evidence: the constructor of t_hero and get_generic() fix the members; the debug map has
// the names of the functions.
#ifndef DEFAULT_HEROES_H
#define DEFAULT_HEROES_H

#include <assert.h>

#include <streambuf>
#include <string>
#include <vector>

#include "bool_array.h"
#include "hero_class.h"

struct t_default_hero
{
	std::string  biography;
	int          biography_id; // the place in the table, -1 for a hero of the map
	t_hero_class hero_class;
	bool         is_male;
	std::string  name;
	int          portrait_id;
	// Two models of its own. If there is no such file, the hero looks like the others of its town.
	std::string  model_name;        // on the map and in combat
	std::string  ranged_model_name; // in combat, if the hero shoots
}; // SIZE(t_default_hero, 0x50)

// How often a map has used each hero already.
class t_default_hero_list
{
public:
	t_default_hero_list();

	t_default_hero              get_generic(int portrait_id) const; // the same face with the name that was used least
	std::vector<t_default_hero> get_unused(t_hero_class hero_class, bool is_male) const;
	bool                        is_portrait_used(int portrait_id) const
	{
		assert(portrait_id >= 0 && portrait_id < m_portrait_count.size());
		return m_portrait_count[portrait_id] > 0;
	}
	void discard(int biography_id, int portrait_id) // the hero is free again
	{
		m_portrait_count[portrait_id]--;
		m_biography_count[biography_id]--;
	}
	bool read(std::streambuf& stream);
	void set_allowed_portrait_list(t_bool_array const& allowed)
	{
		m_allowed_portraits = allowed;
	}
	void use(int biography_id, int portrait_id)
	{
		m_portrait_count[portrait_id]++;
		m_biography_count[biography_id]++;
	}
	bool write(std::streambuf& stream) const;

private:
	std::vector<int> m_portrait_count;
	std::vector<int> m_biography_count;
	t_bool_array     m_allowed_portraits;
}; // SIZE(t_default_hero_list, 0x30)

std::string    get_default_biography(int biography_id);
int            get_default_biography_id_from_portrait_id(int portrait_id);
t_default_hero get_default_hero(int biography_id);
t_hero_class   get_default_hero_class(int biography_id);
bool           get_default_is_male(int biography_id);
std::string    get_default_name(int biography_id);
int            get_default_portrait_id(int biography_id);
bool           hero_allowed_by_default(int portrait_id);

#endif
