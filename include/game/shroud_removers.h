// Objects that show a part of the map to those who visit them.
//
// Evidence: the vftable 0x00993a20 has the functions of the base class; the constructors and the
// destructors have the members.
#ifndef SHROUD_REMOVERS_H
#define SHROUD_REMOVERS_H

#include <bitset>
#include <string>
#include <vector>

#include "adv_magi_eye.h"
#include "adventure_map.h"
#include "idle_processor.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "screen_point.h"
#include "stationary_adventure_object.h"
#include "va.h"

enum t_tile_visibility;

class t_shroud_remover : public t_stationary_adventure_object
{
public:
	t_shroud_remover(t_stationary_adventure_object const& other);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const
	{
		return 1;
	}
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

	virtual void do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual void show_dialog(bool visited, t_adv_map_point const& point);
	VA(0x00842010, 0x34)
	virtual bool get_visited(unsigned int team)
	{
		return m_visited.test(team);
	}
	VA(0x00842050, 0x34)
	virtual void set_visited(unsigned int team)
	{
		m_visited.set(team);
	}

private:
	std::bitset<k_max_players> m_visited; // by team
}; // SIZE(t_shroud_remover, 0x5c)

class t_cartographer : public t_shroud_remover
{
public:
	t_cartographer(t_stationary_adventure_object const& other);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual void show_dialog(bool visited, t_adv_map_point const& point);
}; // SIZE(t_cartographer, 0x5c)

// Shows one eye of the magi after the other.
class t_magi_hut : public t_shroud_remover, public t_idle_processor
{
public:
	t_magi_hut(t_stationary_adventure_object const& other);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual void on_idle();
	virtual void show_dialog(bool visited, t_adv_map_point const& point);

protected:
	void cancel(); // sees the rest of the eyes at once
	bool visit_next_eye(t_tile_visibility visibility);

	int                                         m_team; // of the visitor, -1 for none
	std::vector<t_adv_magi_eye>::const_iterator m_eye;
	bool                                        m_is_eye_visible; // the window shows m_eye
	bool                                        m_is_first_eye;
	t_owned_ptr<t_override_input>               m_input;
	int                                         m_old_level; // what the window showed before
	t_screen_point                              m_old_position;
}; // SIZE(t_magi_hut, 0x94)

class t_tower : public t_shroud_remover
{
public:
	t_tower(t_stationary_adventure_object const& other);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual void show_dialog(bool visited, t_adv_map_point const& point);
}; // SIZE(t_tower, 0x5c)

#endif
