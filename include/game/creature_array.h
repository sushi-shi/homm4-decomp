// The seven stacks of an army or a garrison.
//
// Evidence: the type information of the executable has the bases, and the order of the virtual
// functions is that of their table. The constructors, read_version (0x00640680) and write
// (0x006403b0) have the members.
#ifndef CREATURE_ARRAY_H
#define CREATURE_ARRAY_H

#include <algorithm>
#include <assert.h>
#include <list>
#include <streambuf>

#include "adv_object_map_info.h"
#include "ai_importance.h"
#include "counted_ptr.h"
#include "creature_stack.h"
#include "town_building.h"
#include "uncopyable.h"

class t_abstract_town;
class t_ai_army_data_cache;

// How the army stands at the begin of a battle. The names are those of the buttons
// in the dialog of the army.
enum t_formation_type
{
	k_formation_loose,
	k_formation_tight,
	k_formation_square,
	// Only in a combat, by the place of it:
	k_formation_fort, // of the defender of a fort or citadel
	k_formation_castle,
	k_formation_bridge
};

// What an army that no person leads does while it waits. A number from 0.
enum t_patrol_type
{
	k_patrol_none,  // no choice: it wanders freely
	k_patrol_guard, // attacks what comes near and goes back, whatever radius the map gives
	k_patrol_wander // stays inside the radius that the map gives
};

int const k_guard_radius = 3;           // in cells
int const k_guard_radius_in_place = 1;  // where guards cannot move

class t_creature_array : virtual public t_adv_object_map_info, private t_uncopyable
{
public:
	// The two values below 0 stand for a place of the army; their names are ours.
	enum
	{
		k_size = 7,
		k_any_slot = -1, // add looks for one: with creatures of the same kind, or an empty one
		k_no_slot = -1   // nobody is found or chosen, or a creature in combat was summoned
	};

	t_creature_array();
	explicit t_creature_array(t_creature_array* other); // takes the stacks of the other, which stays empty
	virtual ~t_creature_array();

	virtual void                                change_movement(int amount);
	virtual int                                 compute_scouting_range() const;
	virtual void                                expend_all_movement();
	virtual void                                expend_most_movement(int remaining);
	virtual bool                                is_graveyard() const;
	virtual t_town_type                         get_boat_type() const
	{
		return k_town_none;
	}
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	virtual int                                 get_magic_dampener_bonus() const;
	virtual int                                 get_movement(bool at_sea) const;
	virtual int                                 get_max_movement(bool at_sea) const;
	virtual bool                                select_on_map();
	virtual void                                set_in_combat(bool in_combat);

	virtual t_creature_array* get_creature_array();

	bool add(t_artifact const& artifact); // gives it to the leader
	bool add(t_counted_ptr<t_creature_stack> stack, int index); // to any place with k_any_slot
	bool add(t_creature_type type, int count, int index = k_any_slot);
	void add_bonus(t_stat_type stat, int amount);
	void add_experience(int experience, t_adventure_frame* frame, bool equally);
	bool add_move_bonus(int amount, t_qualified_adv_object_type const& source, int time);
	bool can_add(t_creature_type type) const;
	bool can_add_hero() const;
	void check_hero_levels(bool show_dialogs);
	void clear();
	void clear(int index);
	void consolidate(); // joins stacks of the same creatures
	void copy_extra_properties(t_creature_array const& other);
	bool empty() const;
	int  find(t_hero const* hero) const; // k_no_slot if it is not here
	int  find(t_creature_type type) const;

	t_ai_army_data_cache*  get_ai_data_cache() const;
	t_hero*                get_any_hero();
	t_hero const*          get_any_hero() const;
	t_skill_mastery        get_anti_stealth_level() const;
	int                    get_empty_slot_count() const;
	int                    get_experience_value() const;
	int                    get_fastest_raw_move() const;
	t_formation_type       get_formation() const
	{
		return m_formation;
	}
	int             get_hero_count() const;
	int             get_max_movement() const
	{
		return get_max_movement(is_boat());
	}
	t_ai_importance get_importance() const
	{
		return m_importance;
	}
	t_adv_map_point const& get_initial_location() const;
	t_creature_stack&      get_leader()
	{
		return *m_stacks[get_leader_index()];
	}
	t_creature_stack const& get_leader() const
	{
		return *m_stacks[get_leader_index()];
	}
	int           get_leader_index() const;
	int           get_living_hero_count() const;
	int           get_morale(t_town_type alignment) const;
	t_hero const* get_most_powerful_skill(t_skill_type skill) const
	{
		return get_most_powerful_skill_const(skill);
	}
	t_hero* get_most_powerful_skill(t_skill_type skill)
	{
		return const_cast<t_hero*>(get_most_powerful_skill_const(skill));
	}
	int         get_most_powerful_skill_power(t_skill_type skill) const;
	int         get_move_cost(t_terrain_type terrain) const;
	int         get_movement() const
	{
		return get_movement(is_boat());
	}
	// Of one stack, in hundredths.
	int get_max_movement(t_creature_stack const& stack, bool at_sea) const
	{
		return get_movement_modifier(stack, at_sea) * stack.get_raw_adventure_movement();
	}
	int get_max_movement(t_creature_stack const& stack) const
	{
		return get_max_movement(stack, is_boat());
	}
	int get_movement(t_creature_stack const& stack, bool at_sea) const
	{
		return get_movement_modifier(stack, at_sea) * stack.get_raw_adventure_movement_left();
	}
	int get_movement(t_creature_stack const& stack) const
	{
		return get_movement(stack, is_boat());
	}
	float       get_movement_modifier(t_creature_stack const& stack, bool at_sea) const;
	signed char get_patrol_radius() const
	{
		return m_patrol_radius;
	}
	t_patrol_type get_patrol_type() const
	{
		return m_patrol_type;
	}
	int             get_recruitment_discount() const;
	int             get_shortest_bonus(t_qualified_adv_object_type const& source) const;
	t_skill_mastery get_skill(t_skill_type skill, t_hero** hero) const;
	t_skill_mastery get_stealth_level() const;
	t_hero*         get_strongest_hero();
	t_hero const*   get_strongest_hero() const;
	t_hero*         get_weakest_hero();
	t_hero const*   get_weakest_hero() const;
	bool            has_seamans_hat() const;
	void            initialize();
	bool            is_alive() const;
	bool            is_aquatic() const;
	bool            is_full_army() const;
	bool            is_in_patrol_radius(t_adv_map_point const& point) const;
	void            learn_spells(t_town const* town);
	void            move_creatures_from(t_creature_array& other);
	void            on_begin_turn();
	void            on_end_turn();
	bool            preplacement(t_adventure_map& map, int pass, t_player* player);
	void            process_new_day(bool creatures_grow);
	bool            read(std::streambuf& stream);
	bool            read_from_map(std::streambuf& stream);
	void            read_postplacement(t_adventure_map& map);
	bool            read_summary_from_map(std::streambuf& stream); // only the first stack
	bool            read_version(std::streambuf& stream, int version);
	void            remove(int count, int index);
	void            set_ai_data_cache(t_counted_ptr<t_ai_army_data_cache> cache);
	void            set_formation(t_formation_type formation)
	{
		m_formation = formation;
	}
	void set_importance(t_ai_importance importance)
	{
		m_importance = importance;
	}
	void set_initial_location(t_adv_map_point const& location);
	void set_patrol_radius(signed char radius);
	void set_patrol_type(t_patrol_type type);
	void swap(t_creature_array& other);
	void swap(t_counted_ptr<t_creature_stack>& stack, int index)
	{
		std::swap(stack, m_stacks[index]);
	}
	void swap_creatures(t_creature_array& other);
	void visit_town(t_abstract_town* town);
	bool write(std::streambuf& stream) const;

	t_creature_stack const* ai_get_most_powerful(float& best, float& total) const;
	void                    ai_start_turn();
	float                   ai_value() const;
	float                   ai_value_creatures(bool) const;
	float                   ai_value_including_dead() const;

	t_creature_stack& operator[](int index)
	{
		return *m_stacks[index];
	}
	t_creature_stack const& operator[](int index) const
	{
		return *m_stacks[index];
	}

protected:
	virtual void post_change();

	t_hero const* get_most_powerful_skill_const(t_skill_type skill) const;
	int           get_move_bonus(bool at_sea) const;
	float         get_move_multiplier(bool at_sea) const;

	t_counted_ptr<t_ai_army_data_cache> m_ai_data_cache;

private:
	t_ai_importance                     m_importance;
	t_counted_ptr<t_creature_stack>     m_stacks[k_size]; // an empty place holds an empty stack
	t_formation_type                    m_formation;

protected:
	t_adv_map_point m_initial_location;
	t_patrol_type   m_patrol_type;
	signed char     m_patrol_radius; // or k_unlimited_patrol_radius
}; // SIZE(t_creature_array, 0x50)

// Evidence: adventure_ai and ai_town_data_cache of the debug build have the functions of this list
// where they read this header, so something here uses the list. What it was is not known; this type
// of an iterator and its name are ours.
typedef std::list<t_creature_array*>::iterator t_creature_array_iterator;

// Would the creatures of the two fit into one army?
bool can_combine(t_creature_array const& left, t_creature_array const& right);

// Adds the creatures of a building in the number that they grow in a week.
void add_start_creature(t_creature_array& army, t_town_type town, t_town_building building);

#endif
