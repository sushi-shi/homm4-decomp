// A university sells every hero any number of the four skills that it teaches: secondary skills of
// magic in the magic university, of might in the war college.
//
// Evidence: the constructor (0x00765e40), read, write and set_available_skills have the members;
// the debug map has the names of the classes and functions.
#ifndef MAGIC_UNIVERSITY_H
#define MAGIC_UNIVERSITY_H

#include <vector>

#include "bool_array.h"
#include "hero.h"
#include "skill_set.h"
#include "stationary_adventure_object.h"


class t_magic_university : public t_stationary_adventure_object
{
public:
	t_magic_university(t_stationary_adventure_object const& object);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

	void select_heroes_dialog(std::vector<t_hero*> const& heroes, t_adventure_frame* frame, t_army* army);

protected:
	enum
	{
		k_skill_count = 4
	};

	virtual t_skill_set const& get_default_available_skill_set();

	// The skill that is worth most to the hero, or k_skill_none if the army cannot pay for any
	// that the hero can learn.
	t_skill_type get_best_compatible_skill(t_hero const* hero, t_creature_array const* army) const;
	float        sum_available_skill_values(t_creature_array const& army) const;

	t_skill_set               m_allowed_skills;
	t_skill_set               m_preferred_skills;
	std::vector<t_skill_type> m_skills; // those it teaches
	t_bool_array              m_visited_players;

private:
	void set_available_skills();
}; // SIZE(t_magic_university, 0x88)

class t_war_college : public t_magic_university
{
public:
	t_war_college(t_stationary_adventure_object const& object);

	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;

protected:
	virtual t_skill_set const& get_default_available_skill_set();
}; // SIZE(t_war_college, 0x88)

#endif
