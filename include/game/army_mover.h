// Moves an army over the adventure map, one step whenever the program is idle.
//
// Evidence: the function table 0x0097B37C and those of the classes that are derived from it, and the constructor
// (0x005437D0). The debug map has the names of the functions; the names of the members are ours.
#ifndef ARMY_MOVER_H
#define ARMY_MOVER_H

#include <vector>

#include "adv_map_point.h"
#include "adventure_path.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "idle_processor.h"
#include "screen_point.h"

class t_adventure_map_window;
class t_adventure_path_finder;
class t_army;
class t_hero;
class t_managed_sound;

class t_army_mover : public t_idle_processor_no_delay, public t_counted_object
{
public:
	t_army_mover(t_adventure_map_window* window, t_army* army, bool unknown, t_adventure_path_finder const* path_finder);
	virtual ~t_army_mover();

	void                   cancel_move();
	t_adv_map_point const& get_actual_destination() const;
	t_army*                get_army() const
	{
		return m_army;
	}
	bool                   is_done() const;
	bool                   is_multiple_turn_move() const; // the way is longer than the army can go today
	void                   pause();
	virtual void           on_idle();
	void                   unpause();

protected:
	t_army_mover();

	virtual void activate_trigger();
	void         do_hidden_move();
	void         do_movement();
	void         end_move();
	void         enter_new_square();
	virtual void expend_movement(int amount);
	void         finish_path();
	void         initialize(t_adventure_map_window* window, t_army* army, bool unknown, t_adventure_path_finder const* path_finder,
	                        bool unknown_2);
	virtual void mark_eluded_armies();
	void         mark_eluded_army(t_army const& army);
	virtual void on_end();
	virtual void on_starting_new_square()
	{
	}
	void         prepare_move(int index);
	void         report_stealth();
	virtual void start_new_square();
	virtual void trigger_event();

	// What a hero has earned with stealth.
	struct t_stealth_experience
	{
		t_hero* hero;
		int     experience;
	};

	t_adv_map_point                       m_actual_destination;
	t_counted_ptr<t_army>                 m_army;
	int                                   m_square_distance; // that is left of the way to the next square
	int                                   m_half_distance;
	t_screen_point                        m_step;
	int                                   m_distance; // that is left of the way
	int                                   m_speed;    // the distance of a step
	int                                   m_scale;
	bool                                  m_is_multiple_turn_move;
	int                                   m_steps_left;
	bool                                  m_is_done;
	bool                                  m_has_trigger;
	bool                                  m_in_event;
	bool                                  m_is_visible;
	bool                                  m_leaves_boat;
	bool                                  m_unknown_61;
	int                                   m_movement_used;
	t_counted_ptr<t_managed_sound>        m_sound;
	t_screen_point                        m_offset;
	t_adv_map_point                       m_start;
	t_adventure_path                      m_path;
	t_counted_ptr<t_counted_object>       m_unknown_98;
	std::vector<t_stealth_experience>     m_stealth_experience;
	int                                   m_path_index;
	t_adventure_path_point                m_trigger_point;
	t_counted_ptr<t_adventure_map_window> m_window;
};

// An army of another player.
class t_enemy_army_mover : public t_army_mover
{
public:
	t_enemy_army_mover(t_adventure_map_window* window, t_army* army);

protected:
	virtual void expend_movement(int amount)
	{
	}
	virtual void mark_eluded_armies()
	{
	}
	virtual void on_end();
};

// It attacks an army that has come too near.
class t_enemy_army_attack : public t_enemy_army_mover
{
public:
	t_enemy_army_attack(t_adventure_map_window* window, t_army* army, t_army* target);

protected:
	virtual void activate_trigger();
	virtual void on_end();

	t_counted_ptr<t_army> m_target;
};

#endif
