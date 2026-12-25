// A hut where every hero may learn the basic mastery of one primary skill for nothing: of might in
// the hut of the beastmaster, of magic in the hut of the witch.
//
// Evidence: the constructor (0x0058ab00), read, write and place have the members; the debug map has
// the names of the classes and functions.
#ifndef BEASTMASTER_HUT_H
#define BEASTMASTER_HUT_H

#include <string>

#include "bool_array.h"
#include "skill_set.h"
#include "stationary_adventure_object.h"

class t_beastmaster_hut : public t_stationary_adventure_object
{
public:
	t_beastmaster_hut(t_stationary_adventure_object const& object);

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual std::string get_balloon_help() const;
	virtual int         get_version() const;
	virtual void        place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool        read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool        write(std::streambuf& stream) const;

protected:
	virtual t_skill_set const& get_default_available_skill_set();

	void show_dialog(std::string const& text, t_level_map_point_2d point); // with the skill

	t_skill_set  m_allowed_skills;
	t_skill_set  m_preferred_skills;
	t_skill_type m_skill;
	t_bool_array m_visited_players;
}; // SIZE(t_beastmaster_hut, 0x7c)

class t_witch_hut : public t_beastmaster_hut
{
public:
	t_witch_hut(t_stationary_adventure_object const& object);

protected:
	virtual t_skill_set const& get_default_available_skill_set();
}; // SIZE(t_witch_hut, 0x7c)

#endif
