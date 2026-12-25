// A mine without an owner, which creatures guard. The army that defeats them gets
// the mine, with its events.
//
// Its functions for the events are those of t_ownable_garrisonable_adv_object, written once more.
//
// Evidence: the debug map has the class.
#ifndef ADV_ABANDONED_MINE_H
#define ADV_ABANDONED_MINE_H

#include <streambuf>
#include <string>
#include <vector>

#include "bool_array.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "material.h"
#include "ownable_garrisonable_adv_object.h"
#include "owned_adv_object.h"

class t_adv_abandoned_mine : public t_stationary_adventure_object, public t_creature_array
{
public:
	t_adv_abandoned_mine(std::string const& model_name);

	t_material get_material() const
	{
		return static_cast<t_material>(get_type().major_subtype());
	}

	virtual void            activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                         t_adventure_frame* frame);
	virtual float           ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float           ai_activation_value_drop(t_creature_array const& army) const;
	virtual t_skill_mastery get_anti_stealth_level() const;
	virtual int             get_version() const;
	virtual void            initialize(t_adventure_map& map);
	virtual void            on_begin_turn();
	virtual void            on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
	                                      t_adventure_frame* frame);
	virtual void            on_end_turn();
	virtual void            on_event_record_start();
	virtual void            place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool            preplacement(t_adventure_map& map, int pass);
	virtual bool            process_continuous_events(t_adventure_map& map);
	virtual void            process_new_day();
	virtual bool            process_timed_events(t_adventure_map& map, bool new_day);
	virtual bool            process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual bool            read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool            read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void            read_postplacement(t_adventure_map& map);
	virtual void            right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void            update_state();
	virtual bool            write(std::streambuf& stream) const;

protected:
	void default_garrison();
	void execute_script(t_garrison_scriptable_event event, t_army* army);
	bool read_built_in_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_continuous_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_events(std::streambuf& stream, int version);
	bool read_garrison_from_map(std::streambuf& stream, unsigned short version);
	bool read_timed_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_triggerable_events_from_map(std::streambuf& stream, unsigned short version);
	void visit(t_army* army, t_adventure_frame* frame, t_creature_array& losses);
	bool write_events(std::streambuf& stream) const;

	t_counted_ptr<t_ownable_built_in_event>                  m_built_in_events[k_garrison_scriptable_event_count];
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  m_continuous_events;
	std::vector<t_counted_ptr<t_ownable_timed_event> >       m_timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > m_triggerable_events;
	// The players who know the creatures: after a visit, or a right click with enough scouting.
	t_bool_array                                             m_visited;
}; // SIZE(t_adv_abandoned_mine, 0xf0)

#endif
