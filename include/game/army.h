// An army on the adventure map, or an empty ship, or what is left of a beaten army.
//
// Evidence: as for adventure_object.h; the constructors, the functions that read and write an army,
// and init() (0x005204f0) fix the members.
#ifndef ARMY_H
#define ARMY_H

#include <vector>

#include "actor.h"
#include "adventure_path.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "ownable_event.h"
#include "town_type.h"
#include "uncopyable.h"

class t_respawn_point;

// The standard events of an army in the campaign editor: Encountered, Defeated, Victorious. The
// names follow the keywords of its texts (army_event_begin_combat_str).
enum t_army_scriptable_event
{
	k_army_event_begin_combat, // for both armies, before they fight
	k_army_event_lose_combat,
	k_army_event_win_combat,

	k_army_scriptable_event_count
};

class t_army : public t_actor, public t_creature_array
{
public:
	typedef std::vector<t_counted_ptr<t_ownable_continuous_event> >  t_continuous_event_vector;
	typedef std::vector<t_counted_ptr<t_ownable_timed_event> >       t_timed_event_vector;
	typedef std::vector<t_counted_ptr<t_ownable_triggerable_event> > t_triggerable_event_vector;

	// The events as a map has them.
	class t_events : private t_uncopyable
	{
		friend class t_army;

	public:
		t_events();

		bool read_from_map(std::streambuf& stream, int version);

	private:
		bool read_built_in_events_from_map(std::streambuf& stream, int version);

		t_counted_ptr<t_ownable_built_in_event> m_built_in_events[k_army_scriptable_event_count];
		t_continuous_event_vector               m_continuous_events;
		t_timed_event_vector                    m_timed_events;
		t_triggerable_event_vector              m_triggerable_events;
	}; // SIZE(t_events, 0x3c)

	t_army();
	t_army(t_creature_array* creatures); // takes the creatures away
	t_army(t_army* other);               // takes the creatures away
	t_army(t_town_type boat_type);       // an empty ship
	t_army(t_creature_type creature, int count, int creature_experience, int growth, int hero_experience,
	       t_patrol_type patrol_type, unsigned char patrol_radius, t_adv_map_point location);
	virtual ~t_army();

	virtual void                     activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                                  t_adventure_frame* frame);
	virtual float                    ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool                     blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual bool                     can_be_hidden() const;
	virtual void                     change_movement(int amount);
	virtual void                     destroy();
	virtual void                     expend_all_movement();
	virtual void                     expend_most_movement(int remaining);
	virtual t_skill_mastery          get_anti_stealth_level() const;
	virtual t_army*                  get_army();
	virtual t_army const*            get_army() const;
	virtual int                      get_attack_range() const;
	virtual t_town_type              get_boat_type() const
	{
		return m_boat_type;
	}
	virtual t_bitmap_cursor const&   get_cursor(t_adventure_map_window const& window, t_army const* army) const;
	virtual t_footprint const&       get_footprint() const;
	virtual t_adv_object_icon_type   get_icon_type() const;
	virtual t_adv_actor_model const& get_model() const;
	virtual std::string              get_name() const;
	virtual int                      get_owner_number() const;
	virtual t_player_color           get_player_color() const;
	virtual int                      get_scouting_range() const;
	virtual int                      get_subimage_depth_offset(int subimage) const;
	virtual int                      get_version() const;
	virtual void                     initialize(t_adventure_map& map);
	virtual bool                     is_boat() const;
	virtual bool                     is_graveyard() const;
	virtual bool                     is_removable() const;
	virtual bool                     is_triggered_by(t_creature_array const& army) const;
	virtual bool                     is_visible_to(int team) const;
	virtual void                     on_begin_turn();
	virtual void                     on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
	                                               t_adventure_frame* frame);
	virtual void                     on_end_turn();
	virtual void                     place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool                     preplacement(t_adventure_map& map, int pass);
	virtual bool                     process_continuous_events(t_adventure_map& map);
	virtual void                     process_new_day();
	virtual bool                     process_timed_events(t_adventure_map& map, bool new_day);
	virtual bool                     process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual bool                     read(std::streambuf& stream, int version);
	virtual bool                     read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void                     read_postplacement(t_adventure_map& map);
	virtual void                     right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool                     select_on_map();
	virtual void                     set_in_combat(bool in_combat);
	virtual bool                     subimage_is_underlay(int subimage) const;
	virtual bool                     trigger_event(t_army& army);
	virtual void                     update_state();
	virtual bool                     write_object(std::streambuf& stream) const;

	int               ai_get_wander_direction() const; // less than 0 for none
	void              ai_set_wander_direction(int direction);
	float             ai_value() const
	{
		return t_creature_array::ai_value();
	}
	void              execute_script(t_army_scriptable_event event_type, t_army* other_army);
	t_creature_array& get_creatures()
	{
		return *this;
	}
	t_creature_array const& get_creatures() const
	{
		return *this;
	}
	t_adv_map_point const& get_destination() const // its row is less than 0 if there is none
	{
		return m_destination;
	}
	int                     get_next_step_cost() const;
	t_player_color          get_owner_color() const;
	t_adventure_path const& get_path() const
	{
		return m_path;
	}
	t_respawn_point get_respawn_data() const;
	bool            get_sleeping() const
	{
		return m_sleeping;
	}
	void leave_boat(t_level_map_point_2d const& point);
	void move(t_level_map_point_2d const& point);
	void teleport(t_adv_map_point const& point)
	{
		t_adventure_object::move(point);
	}
	void expend_embarkation_movement();
	void set_boat_type(t_town_type type)
	{
		m_boat_type = type;
	}
	void set_owner(int player_number); // less than 0 for nobody
	void set_path(t_adventure_path const& path);
	void set_sleeping(bool sleeping)
	{
		m_sleeping = sleeping;
	}
	void take_events(t_events& events);
	// The origin is where this army, not the other one, stood before the combat. It
	// goes back there if it wins.
	void touch_armies(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame,
	                  t_adv_map_point const& origin);
	void trigger_events(); // of the objects on the cell of the army

protected:
	virtual int compute_scouting_range() const;

	void add_to_owner_army_list();
	void add_to_owner_graveyard_list();
	void add_to_owner_lists();
	void add_to_owner_object_list();
	void compute_initial_alignment_and_xp();
	void do_charm(t_army* army, t_adventure_frame* frame);
	void init();
	void remove_from_owner_army_list();
	void remove_from_owner_graveyard_list();
	void remove_from_owner_lists();
	void remove_from_owner_object_list();
	void update_frame();
	void update_scouting_range();

private:
	bool read_built_in_events(std::streambuf& stream, int version, int script_version);
	bool write_built_in_events(std::streambuf& stream) const;

	bool                                    m_add_start_creatures; // when the map is ready
	t_ai_importance                         m_initial_importance;
	int                                     m_ai_wander_direction;
	t_town_type                             m_boat_type; // -1 for an army on land
	t_counted_ptr<t_ownable_built_in_event> m_built_in_events[k_army_scriptable_event_count];
	t_continuous_event_vector               m_continuous_events;
	bool                                    m_in_combat;
	t_town_type                             m_initial_alignment; // with this and the next three an army comes back
	int                                     m_initial_creature_experience;
	int                                     m_initial_growth; // of the experience, in a day; saved, but nothing uses it
	int                                     m_initial_hero_experience;
	bool                                    m_is_graveyard : 1;
	bool                                    m_in_owner_army_list : 1;
	bool                                    m_in_owner_graveyard_list : 1;
	bool                                    m_in_owner_object_list : 1;
	t_cached_ptr<t_adv_actor_model>         m_model;
	int                                     m_owner_number;
	t_adventure_path                        m_path;
	t_adv_map_point                         m_destination;
	int                                     m_partial_movement; // what the army has spent on the next step
	t_player_color                          m_initial_color; // the owner that the map gives, until the players have numbers
	int                                     m_scouting_range;
	bool                                    m_sleeping;
	t_timed_event_vector                    m_timed_events;
	t_adv_map_point                         m_trigger_location; // where the army last set off the objects of a cell
	t_triggerable_event_vector              m_triggerable_events;
}; // SIZE(t_army, 0x180)

// Moves the creatures of the second army that have a place in the first one.
void merge(t_creature_array& destination, t_creature_array& source);

#endif
