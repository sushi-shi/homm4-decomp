// The computer player on the adventure map. Its one object belongs to the map and plays for all
// computer players in turn.
//
// Evidence: the functions of the debug build have their names; most names of members are ours.
#ifndef ADVENTURE_AI_H
#define ADVENTURE_AI_H

// Evidence: the headers of the library stand behind ours. In the debug build streambuf_operators.h
// is read in front of <string>, which each of <bitset> and <fstream> includes.
#include "adv_map_point.h"
#include "adventure_path.h"
#include "adventure_path_finder.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "creature_type.h"
#include "danger_map.h"
#include "default_heroes.h"
#include "int_array.h"
#include "material_array.h"
#include "owned_ptr.h"
#include "production_option.h"
#include "spell.h"
#include "town_building.h"
#include "town_type.h"

#include <bitset>
#include <fstream>
#include <list>
#include <map>
#include <memory>
#include <vector>

class t_adv_dwelling;
class t_adventure_ai;
class t_adventure_frame;
class t_adventure_map;
class t_adventure_object;
class t_adventure_tile;
class t_ai_army_data_cache;
class t_ai_army_mover;
class t_army;
class t_hero;
class t_player;
class t_progress_handler;
class t_town;
class t_town_list;

struct t_compare_creature_array_pair
{
	bool operator()(std::pair<t_creature_array const*, t_creature_array const*> const& left,
	                std::pair<t_creature_array const*, t_creature_array const*> const& right) const;
};

// What the computer player has worked out about armies and stacks.
class t_adv_ai_data_cache
{
public:
	struct t_distance_point
	{
		int index; // get_map_index() of the cell
		int distance;
	};

	t_adv_ai_data_cache();

	float                                 get_ai_value(t_creature_array const* army);
	float                                 get_ai_value(t_creature_stack const* stack);
	float                                 get_ai_value(t_town const* town);
	int                                   get_alignment_modifier(t_creature_array const* army, t_town_type alignment);
	t_int_array<k_town_type_count> const& get_alignment_modifiers(t_creature_array const* army);
	// The cells that the army comes to and how far they are. They are computed again if the army
	// has moved.
	std::vector<t_distance_point> const& get_distance_points(t_adventure_map* map, t_adv_map_point const& position,
	                                                         int movement, t_creature_array* army);
	// The places that the army can attack in its next turn.
	std::list<t_adv_map_point> const& get_danger_points(t_adventure_map* map, t_creature_array* army);
	// The places near the object.
	std::list<t_adv_map_point> const& get_value_points(t_adventure_map* map, t_adventure_object const* object, t_player* player);
	void                              reset_ai_value(t_creature_array const* army);
	void                              reset_ai_value(t_creature_stack const* stack);
	void                              reset_ai_value(t_town const* town);
	void                              reset_army();
	void                              reset_danger();
	void                              reset_player();
	float                             value_lost_in_combat(t_creature_array const& attacker, t_creature_array const& defender,
	                                                       bool at_attacker);
	float                             value_of_combat(t_creature_array const& attacker, t_creature_array const& defender);
	float value_of_creature_swap(t_adventure_ai const& ai, t_creature_array const& left, t_creature_array const& right);

protected:
	struct t_distance_map_info
	{
		std::vector<t_distance_point> points;
		t_adv_map_point               position; // where the army stood,
		int                           movement; // and what it could still move
	};

	void build_distance_points(t_adventure_map& map, t_distance_map_info& info, t_adv_map_point const& position,
	                           int movement, t_creature_array* army);

private:
	typedef std::pair<t_creature_array const*, t_creature_array const*>                     t_creature_array_pair;
	typedef std::map<t_creature_array_pair, float, t_compare_creature_array_pair>           t_pair_value_map;

	std::map<t_creature_array const*, t_int_array<k_town_type_count> > m_alignment_modifiers;
	std::map<t_creature_array const*, float>                           m_army_values;
	t_pair_value_map                                                   m_combat_values;
	t_pair_value_map                                                   m_combat_losses;
	std::map<t_creature_array const*, std::list<t_adv_map_point> >     m_danger_points;
	std::map<t_creature_array const*, t_distance_map_info>             m_distance_maps;
	std::map<t_creature_stack const*, float>                           m_stack_values;
	t_pair_value_map                                                   m_swap_values;
	std::map<t_town const*, float>                                     m_town_values;
	std::map<t_adventure_object const*, std::list<t_adv_map_point> >   m_value_points;
}; // SIZE(t_adv_ai_data_cache, 0xa0)

// Evidence: the body stands behind the class above, whose maps are the first to ask for the pair in
// the debug build.
inline bool t_compare_creature_array_pair::operator()(
	std::pair<t_creature_array const*, t_creature_array const*> const& left,
	std::pair<t_creature_array const*, t_creature_array const*> const& right) const
{
	// Retail bug: this is the order of the two objects, not that of the armies, so a
	// pair is never found again.
	if (&left.first < &right.first)
		return true;
	if (&left.first > &right.first)
		return false;
	return &left.second < &right.second;
}

class t_adventure_ai
{
public:
	t_adventure_ai(t_adventure_map& map);
	~t_adventure_ai();

	t_army*                     get_army(); // the current one; a garrison marches out of its town for it
	t_adv_ai_data_cache&        get_cache() const
	{
		return m_data_cache;
	}
	int                         get_buildable_mage_guild_level() const;
	int                         get_mage_guild_level() const;
	t_adventure_path const&     get_current_path() const; // of the army that it moves
	void                        set_current_path(t_adventure_path const& path);
	std::vector<t_spell> const& get_damage_spells() const;
	int                         get_hero_count() const;
	float                       get_land_coverage() const;  // the part of the map that is land
	float                       get_rough_coverage() const; // the part of the map where an army moves slowly
	t_material_array const&     get_boat_cost() const
	{
		return m_boat_cost;
	}
	float                       get_ship_construction_barrier() const;
	t_material_array const&     get_ship_cost() const;
	int                         get_spell_immunity_levels() const;
	bool                        consider_alternate_destinations(bool clear_paths); // while an army moves
	void                        do_neutral_player();
	void                        do_turn(t_adventure_frame* frame);
	void                        halt_movement();
	bool                        ignore_pathing_danger() const;
	bool                        impending_defeat() const;
	bool                        moving_last_army() const
	{
		return m_moving_last_army;
	}
	bool                        read(std::streambuf& stream, int version);
	void                        reset_danger();
	void                        start_game();
	void                        visit_town(t_town& town, t_creature_array& army);
	bool                        write(std::streambuf& stream) const;
	float                       scale_for_aggression(t_player const* player, t_player const* victim) const; // 0 for an ally
	float                       scale_for_combat_aggression(t_player const* attacker, t_player const* defender) const;

protected:
	enum t_wander_target
	{
		k_wander_nowhere,
		k_wander_free_cell,
		k_wander_enemy
	};

	void            apply_trim(int step, int last_step, t_adv_map_point const& destination);
	void            attempt_move(t_adv_map_point const& destination, bool can_change);
	void            build_danger_map();
	void            build_distance_map();
	void            build_damage_spell_list();
	void            calculate_land_coverage();
	void            calculate_mage_guild_level();
	void            calculate_spell_immunity_levels();
	void            calculate_threat();
	int             calculate_value_of_alt_location(t_adv_map_point const& point, float& value);
	float           calculate_value_of_location(t_adv_map_point const& point);
	bool            can_create_army() const;
	bool            choose_alternate_destination(t_adv_map_point& destination, float& value);
	bool            choose_destination(int movement, t_adv_map_point& destination, float& value);
	void            clear_danger_map();
	void            clear_distance_map();
	void            clear_shipyards();
	void            clear_value_map();
	void            consider_army_creation();
	void            consider_building_options();
	void            consider_caravans();
	void            consider_dwelling_caravan(t_counted_ptr<t_adv_dwelling> dwelling, t_town_list& towns);
	void            consider_town_caravans(t_town_list& towns);
	void            convert_town_values_to_scaling_factors(int count, std::vector<float>& values);
	void            count_assets();
	void            end_turn();
	void            find_potential_destinations(std::vector<t_adv_map_point>& destinations, int movement, bool keep_values);
	bool            get_next_army(); // the weakest that can still move
	void            get_point_indices(t_adv_map_point const& point, int& danger_index, int& value_index); // for the two maps
	float           get_product_value(t_town* town, t_town_building building);
	void            apply_value_of_building_prerequisites(t_town* town, float* values);
	void            log_path(int trimmed_step);
	void            mark_army_on_danger_map(t_creature_array* army, bool count_bounty);
	void            mark_army_on_distance_map(t_army* army);
	void            mark_object_on_value_map(t_adventure_object const& object, float value);
	void            mark_shipyards();
	void            move_current_army();
	void            process_garrisoned_army();
	void            process_guarding_army(t_army& army);
	void            process_wandering_army(t_army& army);
	void            reinforce_threatened_town(t_counted_ptr<t_town> town);
	void            reinforce_threatened_towns();
	t_wander_target select_wandering_destination(t_army& army, int direction, int movement, bool only_enemies,
	                                             bool any_direction, int& new_direction);
	void            set_current_army(t_creature_array* army, bool build_map);
	bool            skip_danger_validation(t_creature_array* army) const;
	void            start_turn();
	void            trim_path(t_adv_map_point const& destination);
	void            update_invalidated_threat();

private:
	t_adv_map_point                   m_alternate_destination;
	int                               m_army_count; // armies and garrisons
	int                               m_level_count;
	int                               m_map_size;
	t_material_array                  m_boat_cost;
	int                               m_buildable_mage_guild_level; // Dead in retail (never read)
	bool                              m_bounties_are_counted; // on the map of the danger, in this turn
	t_creature_array*                 m_current_army;           // that is moved now
	t_counted_ptr<t_adventure_object> m_current_army_object;    // keeps it alive
	t_ai_army_data_cache*             m_current_army_data;
	float                             m_current_danger;         // where the army stands
	bool                              m_ignore_pathing_danger;  // it would be lost where it stands, so it cannot get worse
	int                               m_current_position_index; // in the danger map
	t_adv_map_point                   m_current_position;
	float                             m_current_army_value;
	int                               m_current_team;
	t_adventure_path                  m_current_path;
	t_player*                         m_current_player;
	std::vector<t_spell>              m_damage_spells;
	t_counted_ptr<t_danger_map>       m_danger_map;
	mutable t_adv_ai_data_cache       m_data_cache;
	// Dead in retail (never used): how far the nearest of the player's other armies is from each
	// cell, by get_map_index().
	//
	// Evidence: the constructor of the debug build has the size and the calls of this one, but
	// there is a std::vector<unsigned short> in the class; the other vectors are used as what
	// they are.
	std::vector<unsigned short>       m_distance_map;
	std::vector<t_adv_map_point>      m_urgent_destinations; // whoever goes there does not mind the danger
	bool                              m_has_explored;
	bool                              m_has_alternate_destination;
	int                               m_hero_count;
	float                             m_land_coverage;
	int                               m_unknown_168; // Dead in retail (never read): -1, and 0 after the first look at the caravans
	t_creature_array*                 m_last_army;
	std::ofstream                     m_log;
	std::ofstream                     m_unknown_1fc; // Dead in retail (never used): a file for output that nobody opens
	bool                              m_logging;
	t_adventure_map&                  m_map;
	int                               m_map_cell_count;
	std::list<t_adventure_tile*>      m_marked_shipyards; // the water where the player can put a new ship
	t_counted_ptr<t_ai_army_mover>    m_mover;
	int                               m_move_number;
	bool                              m_moving_last_army;
	t_creature_array*                 m_threat; // to the town of the current garrison
	t_adventure_path_finder           m_path_finder;
	t_progress_handler*               m_progress_handler;
	float                             m_rough_coverage;
	bool                              m_has_single_threat;
	int                               m_spell_immunity_levels;
	int                               m_ship_construction_barrier; // the value of what a ship costs
	bool                              m_town_is_threatened;
	std::vector<float>                m_value_map; // by get_map_index()
}; // SIZE(t_adventure_ai, 0x348)

// An army that only the computer thinks of: it is of a player, but does not stand on the map.
class t_ai_army : public t_creature_array
{
public:
	t_ai_army(t_adventure_map* map, t_player* player);

	virtual t_adventure_ai const* get_ai() const;
	virtual t_adventure_map*      get_map() const;
	virtual int                   get_owner_number() const;

private:
	t_adventure_map* m_map;
	t_player*        m_player;
}; // SIZE(t_ai_army, 0x58)

// Divides the creatures of two armies so that the stronger one becomes as strong as it
// can. It works with copies.
//
// Evidence: this source has the bodies, and t_army::do_charm (0x00521780) builds two of them.
class t_ai_army_builder
{
public:
	// If the first army is preferred, it gets the best creatures even if it is the weaker one.
	t_ai_army_builder(t_adventure_ai const& ai, t_creature_array const& army, t_creature_array const& other,
	                  bool prefers_first);

	void  build_armies(t_creature_array& army, t_creature_array& other);
	bool  is_target_stronger() const; // the first army gets the best creatures
	float shuffle_armies(); // returns what the stronger army gains
	void  swap_artifacts(t_creature_array& army, t_creature_array& other);

protected:
	void add_army(t_creature_array const& army);
	void add_creature(t_creature_stack const& stack);
	void build_initial_armies(t_creature_array const& army, t_creature_array const& other);
	bool find_best_swap(int& weak_index, int& strong_index);
	void init(t_creature_array const& army, t_creature_array const& other);
	bool merge_with_existing_data(t_creature_stack const& stack);
	void transfer_armies(t_creature_array const& army, t_creature_array const& other);

private:
	typedef std::vector<t_counted_ptr<t_creature_stack> > t_creature_list;

	t_adventure_ai const&                 m_ai;
	bool                                  m_cannot_change;
	t_creature_list                       m_creatures; // of both armies, the best first
	bool                                  m_prefers_first;
	t_ai_army                             m_strong_army;
	std::bitset<t_creature_array::k_size> m_strong_locks;
	float                                 m_strong_old_value; // of the stronger army
	t_ai_army                             m_weak_army;
	std::bitset<t_creature_array::k_size> m_weak_locks;
	bool                                  m_is_target_stronger;
};

// What the computer hires with the funds of a player. It tries every offer on copies of the
// armies, takes the one that is worth most for its price, and goes on until nothing is
// worth its price any more.
//
// Evidence: the debug map has the class and its functions, the three constructors (0x004874b0,
// 0x00487820, 0x004879e0) and the destructor have all members. The names of the members are ours.
// The debug build has two numbers for initializers more in every unit that reads this header, those
// of the map of the hired creatures; in adventure_ai its templates come behind those of
// t_ai_army_builder and in front of those of the next header.
class t_creature_purchaser
{
public:
	// The creatures that the army cannot take go to the other one, if there is one.
	t_creature_purchaser(t_town const& town, t_creature_array const& army, t_creature_array const* other, bool can_build,
	                     bool can_hire_heroes);
	t_creature_purchaser(t_town const& town); // for the garrison
	t_creature_purchaser(t_adv_dwelling const& dwelling, t_creature_array const& army);
	virtual ~t_creature_purchaser();

	void                    apply_charges(t_town& town);
	t_material_array const& get_cost() const;
	void                    go_shopping(t_town& town, t_creature_array& army, t_creature_array* other, bool pay_later);
	void                    go_shopping(t_adv_dwelling& dwelling, t_creature_array& army);
	float                   query_shopping_value(); // what the best purchases are worth

protected:
	virtual void calculate_town_purchase_options(t_town const& town);
	virtual void execute_best_purchase(std::vector<t_production_option>::iterator iter, int index, int count, int day);

	void  calculate_dwelling_purchase_options(t_adv_dwelling const& dwelling);
	void  calculate_tavern_options(t_town const& town);
	float do_best_purchase(); // returns what it is worth, 0 if there is none
	void  save_cost();

private:
	t_owned_ptr<t_creature_array>                 m_army; // copies
	t_material_array                              m_cost; // of all purchases
	std::map<t_creature_type, int>                m_hired_creatures;
	int                                           m_discount; // in percent
	bool                                          m_can_hire_heroes;
	t_material_array                              m_funds; // that are left
	std::vector<t_default_hero>                   m_default_heroes; // the options have used them already
	std::vector<t_counted_ptr<t_creature_stack> > m_hero_stacks; // keep the heroes of the options
	t_adventure_map*                              m_map;
	std::vector<t_production_option>              m_options;
	t_player*                                     m_player;
	t_creature_array const*                       m_original_army;
	t_creature_array const*                       m_original_other;
	t_owned_ptr<t_creature_array>                 m_other;
	bool                                          m_has_built; // the town cannot build any more today
	t_town_building                               m_purchased_building; // k_building_none for none
	t_hero*                                       m_purchased_hero;     // NULL for none
	bool                                          m_uses_discretionary_funds;
}; // SIZE(t_creature_purchaser, 0xac)

// The place of a cell in the maps of the computer player, such as t_danger_map.
int get_map_index(t_adventure_map& map, t_adv_map_point const& point);
// The computer player tries changes on a copy.
std::auto_ptr<t_creature_array> ai_copy_of_creature_array(t_creature_array const& army); // with the same stacks
std::auto_ptr<t_creature_array> ai_deep_copy_of_creature_array(t_creature_array const& army);
std::auto_ptr<t_creature_array> ai_deep_copy_of_creature_array_minus_hero(t_creature_array const& army); // with the same heroes
// Gives the best creatures to one of the two armies; true if anything has changed.
// is_left_stronger tells that it was the left one. With destroy_empty an army that has no
// creatures left is destroyed.
bool  shuffle_armies(t_adventure_ai const& ai, t_creature_array& left, t_creature_array& right, bool& is_left_stronger,
                     bool destroy_empty);
// Moves creatures and artifacts into the first army.
void  reinforce_army(t_adventure_ai const& ai, t_creature_array& army, t_creature_array& other);
// Hires what the town has.
void  supplement_army(t_town& town, t_creature_array& army, t_creature_array& other);
// Whether the army wins against the others one after the other. The value is the
// part of it that it loses.
bool  survives_combat_series(t_creature_array* army, std::list<t_creature_array*>* enemies, float& value);
// What the first army gains if it takes the best creatures of the second one and of those
// that the town has for hire.
float value_of_reinforcement(t_town const* town, t_creature_array const& army, t_creature_array const& other);
float value_of_combat(t_creature_array const* attacker, t_creature_array const* defender);
float value_lost_in_combat(t_creature_array const* attacker, t_creature_array const* defender, bool at_attacker);

// Asks the other players to pass the computer to this one.
void request_player(t_adventure_map& map, t_player const* player, bool always);

#endif
