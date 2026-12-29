// One of the players of a game: what they own, what they know and what the computer
// thinks about their funds.
#ifndef PLAYER_H
#define PLAYER_H

#include <assert.h>
#include <bitset>
#include <list>
#include <string>
#include <vector>

#include "abstract_grail_data_source.h"
#include "adventure_object.h"
#include "ai_importance.h"
#include "artifact_type.h"
#include "caravan_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "map_size.h"
#include "material_array.h"
#include "material_values.h"
#include "memory_buffer.h"
#include "obelisk_color.h"
#include "player_color.h"
#include "town_building.h"
#include "town_list.h"
#include "town_type.h"
#include "vector_set.h"

class t_adv_dwelling;
class t_adventure_frame;
class t_adventure_map;
class t_adventure_object;
class t_army;
class t_army_array;
class t_caravan;
class t_creature_array;
class t_creature_stack;
class t_lighthouse;
class t_mine;
class t_network_message;
class t_ownable_garrisonable_adv_object;
class t_quest_origin_site;
class t_sanctuary;
class t_tile_visibility_data;
class t_town;

template <class t_type>
class t_map_segment_overlay;

class t_player : public t_abstract_grail_data_source, public t_counted_object
{
public:
	typedef t_vector_set<t_creature_stack*>                                t_creature_stack_set;
	typedef std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> >   t_garrison_list;
	typedef std::list<t_counted_ptr<t_sanctuary> >                         t_sanctuary_list;

	enum
	{
		k_key_count = 6, // for the gates of the keymasters
		k_max_army_count = 8,
		k_creature_level_count = 4,
		k_ai_artifact_level_count = k_artifact_divine // divine artifacts are left out
	};

	t_player(t_adventure_map* map);
	t_player(t_adventure_map* map, bool is_computer, int team);

	void add(t_caravan* caravan);
	void add(t_adv_dwelling* dwelling);
	void add_army(t_army* army);
	void add_graveyard(t_army* graveyard);
	void add(t_sanctuary* sanctuary);
	void add_garrison(t_ownable_garrisonable_adv_object* garrison);
	void add(t_quest_origin_site* site);
	void add_object(t_adventure_object* object);
	void add_town(t_town* town);
	void add(t_mine* mine);
	void add_lighthouse(t_lighthouse* lighthouse);
	void remove(t_adv_dwelling* dwelling);
	void remove_object(t_adventure_object* object);
	void remove_army(t_army* army);
	void remove_graveyard(t_army* graveyard);
	void remove(t_caravan* caravan);
	void remove(t_mine* mine);
	void remove_garrison(t_ownable_garrisonable_adv_object* garrison);
	void remove_town(t_town* town);
	void remove(t_quest_origin_site* site);
	void remove(t_sanctuary* sanctuary);
	void remove_lighthouse(t_lighthouse* lighthouse);

	t_creature_stack_set build_creature_stack_set() const; // all creatures and heroes of the player
	bool                 can_create_army() const;
	void                 clear_map();
	void                 clear_max_level();
	void                 clear_password();
	void                 eliminate();
	void                 force_elimination(); // at the next check, whatever the player still has
	void                 force_garrison_visits(); // the heroes in the towns learn what these teach
	void                 fractional_gain(t_material material, int amount); // in 256ths
	void                 gain(t_material material, int amount);
	void                 gain(t_material_array const& materials);
	t_town_type          get_alignment() const
	{
		return m_alignment;
	}
	t_army_array*       get_armies();
	t_army_array const* get_armies() const;
	int                 get_battle_score() const
	{
		return m_battle_score;
	}
	unsigned char       get_building_delay() const; // in days, after a town has built
	unsigned int        get_battles_won() const
	{
		return m_battles_won;
	}
	std::list<t_counted_ptr<t_adv_dwelling> > const& get_dwellings() const
	{
		return m_dwellings;
	}
	t_caravan_set const& get_caravans() const
	{
		return m_caravans;
	}
	t_player_color get_color() const
	{
		return m_color;
	}
	t_material_array const& get_fractional_funds() const
	{
		return m_fractional_funds;
	}
	t_material_array const& get_funds() const
	{
		return m_funds;
	}
	t_garrison_list const&  get_garrisons() const;
	t_material_array        get_income(int day) const;
	void                    get_income_text(int day, int material, std::string& text);
	unsigned int            get_last_event_tick() const;
	int                     get_lighthouse_count() const
	{
		return m_lighthouse_count;
	}
	int                      get_magic_dampener_bonus() const;
	float                    get_material_value(int material) const;
	t_material_values const& get_material_values() const;
	unsigned short           get_max_level() const
	{
		return m_max_level;
	}
	std::string const& get_name() const
	{
		return m_name;
	}
	int           get_necromancy_amplifier_bonus() const;
	unsigned long get_network_id() const
	{
		return m_network_id;
	}
	int                get_obelisk_count(t_obelisk_color color) const;
	std::string const& get_password() const;
	int                get_quests_completed_count() const
	{
		return m_quests_completed;
	}
	t_memory_buffer&        get_replay_shroud_buffer();
	t_memory_buffer&        get_replay_terrain_buffer();
	t_sanctuary_list const& get_sanctuary_list() const;
	int                     get_team() const
	{
		return m_team;
	}
	int              get_total_army_experience() const;
	int              get_town_count() const
	{
		return m_towns->size();
	}
	std::vector<t_counted_ptr<t_quest_origin_site> > const& get_quest_origin_sites() const
	{
		return m_quest_origin_sites;
	}
	t_town_list*     get_towns();
	t_material_array get_valued_funds(t_material_array const& funds) const;
	float            get_weekly_creature_growth(int level) const;
	virtual bool     gets_global_grail_effects(t_town_type town_type) const;
	bool             has_key(int color) const;
	bool             has_lost() const;
	bool             has_max_level() const
	{
		return m_has_max_level;
	}
	bool has_password() const;
	void inc_battle_score(int score)
	{
		assert(score >= 0);
		m_battles_won++;
		m_battle_score += score;
	}
	void inc_obelisk_count(t_obelisk_color color);
	void inc_quests_completed()
	{
		m_quests_completed++;
	}
	void initialize(bool is_computer, t_difficulty difficulty);
	bool is_computer() const
	{
		return m_is_computer;
	}
	bool is_eliminated() const;
	bool is_local() const
	{
		return m_is_local;
	}
	void mark_visibility(int player_number, t_map_segment_overlay<t_tile_visibility_data>& overlay) const;
	void on_begin_turn();
	void on_end_turn();
	bool read(std::streambuf& stream, int map_version);
	void record_replay_shroud();
	bool seen_town_booster(t_town_building building) const
	{
		return m_seen_town_boosters[building];
	}
	void set_ai_importance(t_ai_importance importance)
	{
		m_ai_importance = importance;
	}
	void set_alignment(t_town_type alignment)
	{
		m_alignment = alignment;
	}
	void set_color(t_player_color color)
	{
		m_color = color;
	}
	void set_computer(bool is_computer)
	{
		m_is_computer = is_computer;
	}
	void set_funds(t_material_array const& funds);
	void set_key(int color, bool value);
	void set_network_player_id(unsigned long id)
	{
		m_network_id = id;
	}
	void set_material_values(t_material_values const& values);
	void set_max_level(unsigned short level)
	{
		m_max_level = level;
		m_has_max_level = true;
	}
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	void set_local_flag(bool is_local)
	{
		m_is_local = is_local;
	}
	void set_password(std::string const& password);
	void set_seen_town_booster(t_town_building building)
	{
		m_seen_town_boosters.set(building);
	}
	void set_to_computer();
	// The computer of this machine plays on for one whose machine left the game.
	//
	// Evidence: the name is ours. net_player_retired expands its strings only with a helper of less
	// than 40 tuples here, so it is not set_to_player(true, true, 0).
	void set_to_local_computer()
	{
		m_is_local = true;
		m_is_computer = true;
		m_network_id = 0;
	}
	bool can_be_human() const
	{
		return m_can_be_human;
	}
	void set_can_be_human(bool value)
	{
		m_can_be_human = value;
	}
	void set_to_player(bool is_computer, bool is_local, unsigned long network_id)
	{
		m_is_local = is_local;
		m_is_computer = is_computer;
		m_network_id = network_id;
	}
	void spend(t_material material, int amount);
	void spend(t_material_array const& materials);
	bool write(std::streambuf& stream) const;

	void                    ai_calculate_reserved_funds(int day);
	void                    ai_calculate_resource_demand(int day);
	float                   ai_get_artifact_value(t_artifact_level level) const;
	int                     ai_get_discretionary_amount(int material) const;
	t_material_array const& ai_get_discretionary_funds() const;
	void                    ai_set_discretionary_amount(int material, int amount);
	void                    ai_set_discretionary_funds(t_material_array const& funds);
	void                    ai_spend_discretionary(t_material_array const& materials);
	void                    ai_start_turn(t_adventure_map& map);

protected:
	void ai_calculate_artifact_values();
	void ai_calculate_artifact_values(t_creature_array const& army, int* counts);
	void common_construct();
	void net_send_funds(); // tells the other computers

private:
	friend void receive_player_funds(t_adventure_frame* frame, t_network_message* message);

	t_adventure_map*                                    m_map;
	float                                               m_ai_artifact_values[k_ai_artifact_level_count];
	t_material_array                                    m_ai_discretionary_funds;
	t_ai_importance                                     m_ai_importance;
	t_material_array                                    m_ai_reserved_funds;
	t_town_type                                         m_alignment;
	t_counted_ptr<t_army_array>                         m_armies;
	int                                                 m_battle_score;
	unsigned int                                        m_battles_won;
	t_caravan_set                                       m_caravans;
	t_player_color                                      m_color;
	bool                                                m_is_computer;
	float                                               m_weekly_creature_growth[k_creature_level_count]; // the worth of what grows in the towns, by level
	std::list<t_counted_ptr<t_adv_dwelling> >           m_dwellings;
	bool                                                m_is_eliminated;
	bool                                                m_force_elimination;
	t_material_array                                    m_fractional_funds; // in 256ths
	t_material_array                                    m_funds;
	bool                                                m_can_be_human;
	bool                                                m_has_max_level;
	bool                                                m_has_password;
	t_counted_ptr<t_army_array>                         m_graveyards;
	bool                                                m_keys[k_key_count];
	std::string                                         m_unknown_f4; // Dead in retail (never used): nothing names it, and no saved game has it
	int                                                 m_lighthouse_count;
	bool                                                m_is_local; // plays at this computer
	t_material_values                                   m_material_values;
	unsigned short                                      m_max_level; // 65535 without a limit
	std::vector<t_counted_ptr<t_mine> >                 m_mines;
	std::string                                         m_name;
	unsigned long                                       m_network_id;
	int                                                 m_quests_completed;
	int                                                 m_obelisk_counts[k_obelisk_color_count]; // that the player visited
	t_garrison_list                                     m_garrisons;
	std::vector<t_counted_ptr<t_adventure_object> >     m_objects; // all of the above, too
	std::string                                         m_password;
	std::vector<t_counted_ptr<t_quest_origin_site> >    m_quest_origin_sites; // the quests that were taken on
	t_memory_buffer                                     m_replay_shroud;
	unsigned int                                        m_last_event_tick;
	t_memory_buffer                                     m_replay_terrain;
	t_sanctuary_list                                    m_sanctuaries;
	std::bitset<k_town_building_count>                  m_seen_town_boosters;
	int                                                 m_team;
	t_counted_ptr<t_town_list>                          m_towns;
}; // SIZE(t_player, 0x2c0)

void receive_player_funds(t_adventure_frame* frame, t_network_message* message);

int calculate_battle_victory_points(t_creature_array const& winner, t_creature_array const& loser,
                                    t_creature_array const& winner_ally, t_creature_array const& loser_ally,
                                    t_map_size size);

t_material_array get_initial_budget(t_difficulty difficulty);

inline bool same_team(t_player const* left, t_player const* right)
{
	if (left == right)
		return true;
	return left != NULL && right != NULL && left->get_team() == right->get_team();
}

// Another player of the same team; both still play.
inline bool is_ally(t_player const* left, t_player const* right)
{
	if (left == right)
		return false;
	if (left == NULL || right == NULL)
		return false;
	if (left->get_team() != right->get_team())
		return false;
	return !left->is_eliminated() && !right->is_eliminated();
}

// The town of the player or of an ally that is nearest to the start, but not nearer than the
// minimum distance, and a cell next to it where the army can stand. Returns NULL if there is
// none. The flags then tell what was in the way.
t_town* find_nearest_town(t_adventure_map* map, t_player* player, t_adv_map_point const& start, t_adv_map_point& destination,
                          t_creature_array* army, t_town const* excluded_town, bool* enemy_near, bool* no_space,
                          bool avoid_enemies, int minimum_distance, bool* too_near);

#endif
