// The base of everything that stands on the adventure map.
//
// Evidence: the type information of the executable has the bases of all these classes and their places. The virtual
// functions are in the order of the vftables 0x00971054 and 0x00970c88 + 0xc8; the constructor (0x004f93b0) and the short
// functions of the unit adventure_object fix the members.
#ifndef ADVENTURE_OBJECT_H
#define ADVENTURE_OBJECT_H

#include <memory>
#include <streambuf>
#include <string>

#include "adv_map_point.h"
#include "adv_object_map_info.h"
#include "counted_object.h"
#include "creature_array.h"
#include "handler.h"
#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_abstract_adv_object_visitor;
class t_adventure_path_finder;
struct t_adventure_path_point;
class t_adventure_map_window;
class t_adventure_object_cache_manager;
class t_adventure_object_memory_cache;
struct t_bitmap_cursor;
class t_footprint;
struct t_mouse_event;
class t_progress_handler;
class t_tile_visibility_data;
template <class t_pixel>
class t_abstract_bitmap;
template <class t_type>
class t_map_segment_overlay;

enum t_combat_result;
enum t_direction;
enum t_path_search_type;
enum t_adv_object_icon_type;
enum t_skill_mastery;

class t_abstract_adv_object
{
public:
	virtual ~t_abstract_adv_object();

	virtual void                                 accept(t_abstract_adv_object_visitor& visitor) = 0;
	virtual void                                 accept(t_abstract_adv_object_visitor& visitor) const = 0;
	virtual bool                                 animates() const = 0;
	virtual bool                                 can_be_hidden() const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const = 0;
	virtual void draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                            t_screen_point const& point) const = 0;
	virtual void draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point, int opacity) const = 0;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                     t_screen_point const& point) const = 0;
	virtual void draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_footprint const& get_footprint() const = 0;
	virtual t_player_color     get_player_color() const;
	virtual t_screen_rect      get_rect() const = 0;
	virtual t_screen_rect      get_rect(unsigned long time) const = 0;
	virtual t_screen_rect      get_shadow_rect() const = 0;
	virtual t_screen_rect      get_shadow_rect(unsigned long time) const = 0;
	virtual int                get_subimage_count() const = 0;
	virtual int                get_subimage_depth_offset(int subimage) const = 0;
	virtual t_screen_rect      get_subimage_rect(int subimage) const = 0;
	virtual t_screen_rect      get_subimage_rect(int subimage, unsigned long time) const = 0;
	virtual bool               hit_test(unsigned long time, t_screen_point const& point) const = 0;
	virtual bool               is_decorative() const;
	virtual bool               is_visible_to(int team) const;
	virtual bool               needs_redrawing(unsigned long old_time, unsigned long new_time) const = 0;
	virtual bool               subimage_animates(int subimage) const = 0;
	virtual bool               subimage_is_underlay(int subimage) const = 0;
	virtual bool               subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const = 0;
	virtual bool               uses_bridge_heights() const;
	virtual bool               visible_through_obstacles(int subimage) const;
};

// The reference of an object to its last recorded state (adventure_object_memory_cache.h).
// Evidence: 0x004fbc50 and 0x004fbc90 set the members, 0x004f25e0 copies them.
class t_adventure_object_memory_cache_refrence
{
public:
	t_adventure_object_memory_cache_refrence();
	virtual ~t_adventure_object_memory_cache_refrence();

	void set_adventure_manager_for_memory_cache(t_adventure_map* map);
	void set_cache_for_memory_cache(t_adventure_object_memory_cache* cache);
	void set_global_id_for_memory_cache(unsigned int global_id);

private:
	t_counted_ptr<t_adventure_object_memory_cache>  m_cache;
	t_counted_ptr<t_adventure_object_cache_manager> m_cache_manager;
	unsigned int                                    m_global_id_for_cache;
};

class t_adventure_object : virtual public t_abstract_adv_object, virtual public t_adv_object_map_info,
                       public t_counted_object, public t_adventure_object_memory_cache_refrence
{
public:
	t_adventure_object();
	virtual ~t_adventure_object();

	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual t_adventure_ai const*      get_ai() const;
	virtual t_adventure_frame*         get_adventure_frame() const;
	virtual t_adventure_object*        get_adventure_object();
	virtual t_adventure_map*           get_map() const;
	virtual std::string                get_name() const = 0;
	virtual t_adv_map_point            get_position() const
	{
		return m_position;
	}
	virtual bool                       uses_bridge_heights() const;
	virtual std::string                get_balloon_help() const;
	virtual void                   activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                                t_adventure_frame* frame);
	virtual float                      ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float                      ai_activation_value_drop(t_creature_array const& army) const;
	virtual bool                   blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual void                   destroy();
	virtual t_bitmap_cursor const&     get_cursor(t_adventure_map_window const& window, t_army const* army) const;
	virtual t_skill_mastery            get_anti_stealth_level() const;
	virtual int                    get_attack_range() const;
	virtual t_adv_object_icon_type     get_icon_type() const;
	virtual int                    get_scouting_range() const;
	virtual int                    get_version() const;
	virtual void                   initialize(t_adventure_map& map);
	virtual bool                   is_bridge() const;
	virtual bool                   is_event_recordable() const;
	virtual bool                   is_ramp() const;
	virtual bool                   is_removable() const;
	virtual bool                   is_triggered_by(t_creature_array const& army) const;
	virtual void                   left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void                   on_adventure_map_destruction();
	virtual void                   on_begin_turn();
	virtual void                   on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
	                                             t_adventure_frame* frame);
	virtual void                   on_end_turn();
	virtual void                   on_event_record_start();
	virtual void                   on_removed();
	virtual void                   pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual void                   place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool                   preplacement(t_adventure_map& map, int pass);
	virtual void                   preprocess_new_day();
	virtual void                   process_new_day();
	virtual bool                   process_timed_events(t_adventure_map& map, bool new_day);
	virtual bool                   process_continuous_events(t_adventure_map& map);
	virtual bool                   process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual void                   read_postplacement(t_adventure_map& map)
	{
	}
	virtual bool                   read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void                   right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void                   set_event_recordable(bool recordable);
	virtual bool                   trigger_event(t_army& army);
	virtual void                   update_state();
	virtual bool                   write_object(std::streambuf& stream) const = 0;

	// A number that the map gives each of its objects, in the order in which they come to it.
	unsigned int get_global_id() const
	{
		return m_global_id;
	}
	void set_global_id(unsigned int global_id)
	{
		m_global_id = global_id;
		t_adventure_object_memory_cache_refrence::set_global_id_for_memory_cache(global_id);
	}
	int get_map_id() const // less than 0 if the object is not on the map
	{
		return m_map_id;
	}
	bool is_floating() const
	{
		return m_is_floating;
	}
	bool is_on_map() const
	{
		return m_map_id >= 0;
	}
	t_adventure_map_window* get_map_window() const; // 0 if the object is not on a map or nobody sees it
	// Whether the team does not see the object now, or never saw it.
	bool hidden_by_fog_of_war(int team) const;
	bool hidden_by_shroud(int team) const;
	bool is_under_fog_of_war(int team) const; // the same without regard to the options and to the kind of object
	bool is_under_shroud(int team) const;
	void float_object();
	void move(t_adv_map_point const& point);
	// The object is drawn anew when as many moves have ended as were begun.
	void on_move_begin();
	void on_move_end();
	void sink_object();
	// Finds a cell next to the object where the army can stand; the handler may rule out cells.
	bool find_adjacent_space(t_adv_map_point& result, t_creature_array const& army,
	                         t_handler_2<t_adv_map_point const&, bool&> filter
	                         = t_handler_2<t_adv_map_point const&, bool&>()) const;
	bool find_adjacent_space(t_adv_map_point& result, t_creature_array const& army, bool at_sea,
	                         t_handler_2<t_adv_map_point const&, bool&> filter
	                         = t_handler_2<t_adv_map_point const&, bool&>()) const;
	// Finds the nearest cell that the army can reach from the object.
	bool find_nearby_space(t_adv_map_point& result, t_creature_array const& army) const;
	t_skill_mastery get_information_level() const; // what the local player may know of it; less than 0 for nothing
	// Calls the handler with each cell next to the object that sets it off, and with the cell of the object there, until it
	// accepts one.
	bool            scan_adjacent_spaces(t_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&> handler,
	                                     t_adv_map_point& result) const;
	bool            get_trigger_cell(t_adv_map_point& result) const;
	void            mark_visibility(int level, t_map_segment_overlay<t_tile_visibility_data>& overlay) const;

protected:
	void on_owner_changed(int new_player_number, int old_player_number);
	void on_scouting_range_changed(int new_range, int old_range);

	bool             m_event_recordable;
	bool             m_is_floating; // taken off the tiles while it is moved or changed
	unsigned int     m_global_id;
	t_adventure_map* m_map;
	int              m_map_id;
	t_adv_map_point  m_position;
	int              m_move_count;
};

// Evidence: the copies in abstract_town.cpp stand behind that of read_postplacement, so they are defined behind the class.
inline float t_adventure_object::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return 0;
}

inline float t_adventure_object::ai_activation_value_drop(t_creature_array const& army) const
{
	return 0;
}

#endif
