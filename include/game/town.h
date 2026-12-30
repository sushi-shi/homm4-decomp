// A town on the adventure map.
//
// Evidence: the constructors (0x00893980 and 0x00893ba0), write (0x0089bb60) and read
// (0x0089bf40) have the members. The debug map has the names of the functions; the names
// of the members are ours.
#ifndef TOWN_H
#define TOWN_H

#include <bitset>
#include <streambuf>
#include <string>
#include <vector>

#include "abstract_town.h"
#include "caravan.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "hero.h"
#include "map_point_2d.h"
#include "owned_ptr.h"
#include "skill_set.h"
#include "skill_type.h"
#include "spell.h"
#include "terrain_type.h"
#include "town_building.h"
#include "window.h"

class t_ai_town_data_cache;
class t_network_message;
class t_army;
class t_army_array;
enum t_combat_result;

extern t_external_string const          k_text_resurrect_heroes;
extern std::bitset<k_spell_count> const k_town_default_required_spells;
extern std::bitset<k_spell_count> const k_town_default_potential_spells;

int const k_dwelling_count = 8; // of a town, two for each level of creatures

int const k_village_hall_gold = 500; // of a day
int const k_town_hall_gold = 750;
int const k_city_hall_gold = 1000;
int const k_grail_gold = 3000;

// The population of a dwelling is counted in parts of a creature: seven days of
// growth, each in percent.
int const k_population_scale = 700;

// A spell of a mage guild.
struct t_guild_spell
{
	t_spell spell;
	bool    is_available; // the guild has the level for it
};

// A hero of another player who lost a battle.
//
// Evidence: t_town::write has the order of the members.
struct t_town_prisoner
{
	t_counted_ptr<t_hero> hero;
	int                   player_number; // whom the hero belongs to
}; // SIZE(t_town_prisoner, 0x8)

void ai_distribute_value_to_requirements(t_town* town, t_town_building building, float const* values, float* result);

class t_town : public t_abstract_town
{
public:
	// The two armies in a town, for what goes through both. The names are ours.
	enum
	{
		k_garrison,
		k_visiting_army,
		k_army_count
	};

	t_town();
	t_town(std::string const& model_name, t_qualified_adv_object_type const& type);
	t_town(t_abstract_town* other); // takes the place of the other
	virtual ~t_town();

	void  add_prisoner(t_town_prisoner* prisoner);
	bool  adjust_population(int dwelling, int amount);
	float ai_value(bool for_owner) const;
	void  apply_building_delay();
	void  army_attacks_town(t_army* army, t_adv_map_point const& point, t_adv_map_point const& town_point,
	                        t_adventure_frame* frame, t_combat_result& result);
	void  army_visits_town(t_army* army, t_adventure_frame* frame, bool script_only);
	bool  build_ship() const;
	void  buy_building(t_town_building building);
	bool  can_afford(t_town_building building) const;
	bool  can_build(t_town_building building) const;
	bool  can_buy(t_town_building building) const;
	void  check_bonus_buildings(t_army* army, t_window* window, bool visit_garrison);
	void  create_building(t_town_building building);
	void  create_spells(std::bitset<k_spell_count> const& required_spells, std::bitset<k_spell_count> const& potential_spells,
	                    t_adventure_map& map);
	void  display_growth_breakdown_window(t_creature_type type, t_window* window);
	void  display_growth_breakdown_window(t_town_building building, t_window* window);
	bool  find_new_ship_position(t_adv_map_point& result, bool ignore_objects) const;
	void  free_prisoners();
	t_army_array*         get_adjacent_armies();
	t_ai_town_data_cache* get_ai_town_data_cache() const;
	int                   get_gold_production() const;
	int                   get_growth(t_creature_type creature) const; // 0 while its dwelling is not built
	int                   get_growth(t_town_building building) const;
	int                   get_last_treasury_bonus() const
	{
		return m_last_treasury_bonus >> 8;
	}
	t_counted_ptr<t_army> get_last_visiting_army() const
	{
		return m_last_visiting_army;
	}
	t_town_type     get_library_type(t_town_building building) const;
	unsigned char   get_mana_vortex_delay() const // in days, until it can be used again
	{
		return m_mana_vortex_delay;
	}
	int             get_population(t_creature_type creature);
	int             get_population(int dwelling) const;
	t_creature_type get_portal_creature() const
	{
		return m_portal_creature;
	}
	int             get_portal_population() const;
	int             get_tavern_delay() const // in days, until a hero can be hired again
	{
		return m_tavern_delay;
	}
	t_terrain_type get_terrain() const
	{
		return m_terrain;
	}
	std::vector<t_town_prisoner>& get_prisoner_list()
	{
		return m_prisoner_list;
	}
	std::string                      get_requirements_text(t_town_building building) const;
	std::vector<t_skill_type> const& get_school_skills() const
	{
		return m_school_skills;
	}
	std::vector<t_guild_spell> const& get_spells() const // of the mage guild
	{
		return m_spells;
	}
	bool has_built() const; // on this day
	void init();
	// Whether the town can ever have the building, or with the requirements, whether it
	// can come to it by building.
	bool is_enabled(t_town_building building, bool check_requirements = true) const;
	void set_start_buildings();
	void set_start_creatures();
	void set_start_population();
	void setup_school_skills(t_skill_set allowed_skills, t_skill_set required_skills, t_skill_set map_skills);
	int  hire_creatures(t_creature_type type, int count, int gold_cost);
	void set_portal_creature(t_creature_type creature)
	{
		m_portal_creature = creature;
	}
	void set_tavern_delay(int days)
	{
		m_tavern_delay = days;
	}
	void set_visiting_army(t_counted_ptr<t_army> army)
	{
		m_last_visiting_army = army;
	}
	int  use_portal(int count, int gold_cost);
	void use_up_mana_vortex();

	virtual void                   activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                                t_adventure_frame* frame);
	virtual float                  ai_activation_value_drop(t_creature_array const& army) const;
	virtual float                  ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void                   destroy();
	virtual t_skill_mastery        get_anti_stealth_level() const;
	virtual t_bitmap_cursor const& get_cursor(t_adventure_map_window const& window, t_army const* army) const;
	virtual t_town*                get_town()
	{
		return this;
	}
	virtual int  get_version() const;
	virtual bool get_virtual_position(t_adv_map_point& result) const;
	virtual void initialize(t_adventure_map& map);
	virtual bool is_triggered_by(t_creature_array const& army) const;
	virtual void left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void on_begin_turn();
	virtual void on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame);
	virtual void on_end_turn();
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual void preprocess_new_day();
	virtual void process_new_day();
	virtual bool process_timed_events(t_adventure_map& map, bool new_day);
	virtual bool process_continuous_events(t_adventure_map& map);
	virtual bool process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void read_postplacement(t_adventure_map& map);
	virtual void right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool select_on_map();
	virtual void set_owner(int player_number);
	virtual void update_state();
	virtual bool write(std::streambuf& stream) const;

protected:
	int  create_creatures(t_creature_type type, int count, int gold_cost);
	void captured(t_army* army, t_adventure_frame* frame);
	void execute_script(t_town_scriptable_event event, t_army* army);
	void kill_arrived_caravans(t_army* army);
	void neutral_growth();
	void set_terrain();
	bool update_model();
	void update_spells();
	void visit_booster(bool visit_garrison, t_army* army, t_town_building building, t_window* window);
	void visit_single_use(bool visit_garrison, t_army* army, int id, t_town_building building, t_window* window);
	void warn_of_approaching_caravans();

private:
	// What the file of a map says, until the map can choose the spells and the skills.
	struct t_temp_read_from_map_data
	{
		std::bitset<k_spell_count> required_spells;
		std::bitset<k_spell_count> potential_spells;
		t_skill_set                allowed_skills;
		t_skill_set                required_skills;
	};

	void remove_mage_guilds();

	t_owned_ptr<t_ai_town_data_cache>      m_ai_town_data_cache;
	unsigned char                          m_building_delay; // in days, until the town can build again
	t_counted_ptr<t_army>                  m_last_visiting_army;
	unsigned long                          m_last_treasury_bonus; // paid on the last new day, in parts of 256 of a gold piece
	unsigned char                          m_mana_vortex_delay;
	long                                   m_population[k_dwelling_count]; // of each dwelling, in parts of a creature
	int                                    m_portal_experience; // for the creatures of the portal, 100 more each day
	t_creature_type                        m_portal_creature;
	std::vector<t_town_prisoner>           m_prisoner_list;
	int                                    m_single_use_id; // of the academy, the grove or the arena
	std::vector<t_guild_spell>             m_spells;
	std::vector<t_skill_type>              m_school_skills;
	int                                    m_tavern_delay;
	t_owned_ptr<t_temp_read_from_map_data> m_temp_read_from_map_data;
	t_terrain_type                         m_terrain;
	int                                    m_training_grounds_id;
}; // SIZE(t_town, 0x1ac)

// Messages about towns from the players at other computers.
void receive_killed_caravans(t_network_message* message);
void receive_town_lost(t_network_message* message);

#endif
