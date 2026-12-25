// A war institute sells every hero, once, a better mastery of a random skill of might
// that the hero has already.
//
// Evidence: the constructor (0x008c9c30), read and write have the members. In the debug build
// select_heroes_dialog is virtual; the game calls it directly, and hands it the frame.
#ifndef WAR_INSTITUTE_H
#define WAR_INSTITUTE_H

#include "single_use_object.h"
#include "skill.h"
#include "skill_set.h"

class t_war_institute : public t_single_use_object
{
public:
	t_war_institute(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float ai_value_to_hero(t_hero const* hero, t_creature_array const* army) const;
	virtual int   get_version() const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void  visit(t_hero* hero);
	virtual bool  write(std::streambuf& stream) const;

protected:
	t_war_institute(t_skill_set const& allowed_skills, std::string const& model_name);

	std::vector<t_skill> get_upgradable_skills(t_hero* hero) const; // those the place prefers, if there are any
	bool                 has_upgradable_skills(t_hero* hero) const;
	std::vector<t_hero*> select_heroes_dialog(std::vector<t_hero*> const& heroes, std::vector<t_hero*> const& accepted_heroes,
	                                          t_adventure_frame* frame, t_army* army);

	t_skill_set m_allowed_skills;
	t_skill_set m_preferred_skills;
}; // SIZE(t_war_institute, 0x6c)

#endif
