// Moves an army over the adventure map, one step whenever the program is idle.
//
// Evidence: the function table 0x0097b37c and those of the classes that are derived from it,
// and the constructor (0x005437d0). The debug map has the names of the functions; the names
// of the members are ours.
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

// What a hero has earned with stealth.
struct t_stealth_experience
{
	t_hero* hero;
	int     experience;
};

class t_army_mover : public t_idle_processor_no_delay, public t_counted_object
{
public:
	// With only_today the army stops where its movement ends. The path finder knows the enemies
	// near the way; it may be NULL.
	t_army_mover(t_adventure_map_window* window, t_army* army, bool only_today, t_adventure_path_finder const* path_finder);
	virtual ~t_army_mover();

	void                   cancel_move();
	t_adv_map_point const& get_actual_destination() const;
	t_army*                get_army() const;
	bool                   is_done() const;
	bool                   is_multiple_turn_move() const; // the way is longer than the army can go today
	virtual void           on_idle();
	void                   pause();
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
	// Without find_path the way that the mover already has is used.
	void         initialize(t_adventure_map_window* window, t_army* army, bool only_today,
	                        t_adventure_path_finder const* path_finder, bool find_path);
	virtual void mark_eluded_armies();
	void         mark_eluded_army(t_army const& army);
	virtual void on_end();
	virtual void on_starting_new_square();
	void         play_walking_sound();
	void         prepare_move(int frame);
	void         report_stealth();
	virtual void start_new_square();
	virtual void trigger_event();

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
	bool                                  m_only_today;
	int                                   m_movement_used;
	t_counted_ptr<t_managed_sound>        m_sound;
	t_screen_point                        m_offset;
	t_adv_map_point                       m_start;
	t_adventure_path                      m_path;
	t_counted_ptr<t_counted_object>       m_unknown_98; // Dead in retail (never read): nothing sets it; neither the debug build nor Complete names it
	std::vector<t_stealth_experience>     m_stealth_experience;
	int                                   m_path_index;
	t_adventure_path_point                m_trigger_point;
	t_counted_ptr<t_adventure_map_window> m_window;
}; // SIZE(t_army_mover, 0x104)

// An army of another player.
class t_enemy_army_mover : public t_army_mover
{
public:
	t_enemy_army_mover(t_adventure_map_window* window, t_army* army);
	virtual ~t_enemy_army_mover();

protected:
	virtual void expend_movement(int amount);
	virtual void mark_eluded_armies();
	virtual void on_end();
}; // SIZE(t_enemy_army_mover, 0x104)

// It attacks an army that has come too near.
class t_enemy_army_attack : public t_enemy_army_mover
{
public:
	t_enemy_army_attack(t_adventure_map_window* window, t_army* army, t_army* target);
	virtual ~t_enemy_army_attack();

protected:
	virtual void activate_trigger();
	virtual void on_end();

	t_counted_ptr<t_army> m_target;
}; // SIZE(t_enemy_army_attack, 0x108)

#endif
