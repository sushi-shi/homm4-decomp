// A school teaches every hero, once and for gold, one of two primary skills: of magic in the school
// of magic, of might in the school of war.
//
// Evidence: the constructor (0x00819340), read, write and place have the members; the debug map
// has the names of the classes and functions. select_heroes_dialog gets a window there, but the
// game's dialog needs the frame.
#ifndef SCHOOL_OF_MAGIC_H
#define SCHOOL_OF_MAGIC_H

#include "bool_array.h"
#include "single_use_object.h"
#include "skill_set.h"

class t_school_of_magic : public t_single_use_object
{
public:
	t_school_of_magic(std::string const& model_name);

	void select_heroes_dialog(std::vector<t_hero*> const& heroes, t_adventure_frame* frame, t_army* army);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

protected:
	virtual t_skill_set const& get_default_available_skill_set();
	virtual void               visit(t_hero* hero);

	float sum_available_skill_values(t_creature_array const& army) const; // of the two skills, for the heroes who gain by them

	t_skill_set  m_allowed_skills;
	t_skill_set  m_preferred_skills;
	t_skill_type m_first_skill;
	t_skill_type m_second_skill;
	t_bool_array m_visited_players;
}; // SIZE(t_school_of_magic, 0x84)

class t_school_of_war : public t_school_of_magic
{
public:
	t_school_of_war(std::string const& model_name);

	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;

protected:
	virtual t_skill_set const& get_default_available_skill_set();
}; // SIZE(t_school_of_war, 0x84)

#endif
