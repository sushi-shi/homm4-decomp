// The base of everything that stands on the adventure map.
//
// Evidence: the type information of the executable has the bases of all these classes and their places. Only the
// functions that the units matched so far use are declared.
#ifndef ADVENTURE_OBJECT_H
#define ADVENTURE_OBJECT_H

#include <streambuf>
#include <string>

#include "adv_object_map_info.h"
#include "counted_object.h"
#include "handler.h"

class t_adventure_map_window;
class t_bitmap_cursor;
class t_mouse_event;
class t_progress_handler;
class t_tile_visibility_data;
template <class t_type>
class t_map_segment_overlay;

enum t_adv_object_icon_type;
enum t_skill_mastery;

class t_abstract_adv_object
{
public:
	virtual ~t_abstract_adv_object(); // 30 more virtual functions follow
};

class t_adventure_object_memory_cache_refrence
{
public:
	virtual ~t_adventure_object_memory_cache_refrence();

private:
	char m_unknown_4[0xc];
};

class t_adventure_object : virtual public t_abstract_adv_object, virtual public t_adv_object_map_info,
                       public t_counted_object, public t_adventure_object_memory_cache_refrence
{
public:
	virtual ~t_adventure_object();

	virtual std::string                get_name() const = 0;
	virtual std::string                get_balloon_help() const;
	virtual void                   unknown_0c();
	virtual float                      ai_value(t_adventure_ai const& ai, t_creature_array const& army, int unknown) const;
	virtual float                      ai_activation_value_drop(t_creature_array const& army) const;
	virtual void                   unknown_18();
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
	virtual void                   unknown_5c();
	virtual void                   on_end_turn();
	virtual void                   unknown_64();
	virtual void                   on_removed();
	virtual void                   unknown_6c();
	virtual void                   place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool                   preplacement(t_adventure_map& map, int player_number);
	virtual void                   preprocess_new_day();
	virtual void                   process_new_day();
	virtual bool                   process_timed_events(t_adventure_map& map, bool unknown);
	virtual bool                   process_continuous_events(t_adventure_map& map);
	virtual bool                   process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual void                   read_postplacement(t_adventure_map& map);
	virtual bool                   read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void                   right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void                   set_event_recordable(bool recordable);
	virtual bool                   trigger_event(t_army& army);
	virtual void                   update_state();

	// A number that the map gives each of its objects, in the order in which they come to it.
	unsigned int get_global_id() const
	{
		return m_global_id;
	}
	// Finds a cell next to the object where the army can stand; the handler may rule out cells.
	bool find_adjacent_space(t_adv_map_point& result, t_creature_array const& army,
	                         t_handler_2<t_adv_map_point const&, bool&> filter) const;
	bool get_trigger_cell(t_adv_map_point& result) const;
	void mark_visibility(int player_number, t_map_segment_overlay<t_tile_visibility_data>& overlay) const;

private:
	char         m_unknown_1c[4];
	unsigned int m_global_id;
	char         m_unknown_24[0x1c];
};

#endif
