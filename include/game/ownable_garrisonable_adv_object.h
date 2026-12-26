// What stands on the adventure map, belongs to a player and can hold a garrison:
// a mine or a garrison.
//
// Evidence: all its functions; the constructor (0x007d3b30) sets every member, and write_events
// (0x007d4fd0) names the lists of events. The names of the scriptable events follow from the
// callers of execute_script.
#ifndef OWNABLE_GARRISONABLE_ADV_OBJECT_H
#define OWNABLE_GARRISONABLE_ADV_OBJECT_H

#include <vector>

#include "counted_ptr.h"
#include "creature_array.h"
#include "ownable_event.h"
#include "owned_adv_object.h"
#include "sound_cache.h"

// The standard events of a mine or a garrison in the campaign editor: Attacked, Captured,
// Victorious, Entered. The names follow the keywords of its texts (garrison_event.begin_combat).
enum t_garrison_scriptable_event
{
	k_garrison_event_begin_combat,
	k_garrison_event_lose_combat,
	k_garrison_event_win_combat,
	k_garrison_event_entered,
	k_garrison_scriptable_event_count
};

class t_ownable_garrisonable_adv_object : public t_owned_adv_object, public t_creature_array
{
public:
	t_ownable_garrisonable_adv_object(std::string const& model_name);

	bool can_remove_garrison() const
	{
		return m_can_remove_garrison;
	}
	void copy_events(t_counted_ptr<t_ownable_built_in_event>                   built_in_events[k_garrison_scriptable_event_count],
	                 std::vector<t_counted_ptr<t_ownable_continuous_event> > const&  continuous_events,
	                 std::vector<t_counted_ptr<t_ownable_timed_event> > const&       timed_events,
	                 std::vector<t_counted_ptr<t_ownable_triggerable_event> > const& triggerable_events);
	t_creature_array& get_garrison()
	{
		return *this;
	}
	t_creature_array const& get_garrison() const
	{
		return *this;
	}
	void run_garrison_dialog(t_army* army); // no army: the owner only looks at the garrison

	virtual void                               destroy();
	virtual t_skill_mastery                    get_anti_stealth_level() const;
	virtual t_ownable_garrisonable_adv_object* get_ownable_garrison();
	virtual bool                               get_virtual_position(t_adv_map_point& result) const;
	virtual void                               initialize(t_adventure_map& map);
	virtual bool                               is_deleted_by_deletion_marker() const;
	virtual bool                               is_triggered_by(t_creature_array const& army) const;
	virtual void                               on_begin_turn();
	virtual void                               on_end_turn();
	virtual void                               on_event_record_start();
	virtual void                               place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool                               preplacement(t_adventure_map& map, int pass);
	virtual bool                               process_continuous_events(t_adventure_map& map);
	virtual void                               process_new_day();
	virtual bool                               process_timed_events(t_adventure_map& map, bool new_day);
	virtual bool                               process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual bool                               read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void                               read_postplacement(t_adventure_map& map);
	virtual bool                               select_on_map();
	virtual void                               set_owner(int player_number);
	virtual void                               update_state();
	virtual bool                               write(std::streambuf& stream) const;

protected:
	virtual int compute_scouting_range() const;
	void        execute_script(t_garrison_scriptable_event event, t_army* army);
	void        place_gravestone(); // next to it, for the dead heroes who are left of a beaten garrison
	bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type);
	bool        read_data_from_map(std::streambuf& stream, unsigned short version);
	bool        read_version(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	void        set_can_remove_garrison(bool value)
	{
		m_can_remove_garrison = value;
	}

private:
	bool read_built_in_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_continuous_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_events(std::streambuf& stream, int version);
	bool read_garrison_from_map(std::streambuf& stream, unsigned short version);
	bool read_timed_events_from_map(std::streambuf& stream, unsigned short version);
	bool read_triggerable_events_from_map(std::streambuf& stream, unsigned short version);
	bool write_events(std::streambuf& stream) const;

	t_counted_ptr<t_ownable_built_in_event>                  m_built_in_events[k_garrison_scriptable_event_count];
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  m_continuous_events;
	std::vector<t_counted_ptr<t_ownable_timed_event> >       m_timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > m_triggerable_events;
	bool                                                     m_can_remove_garrison; // the owner may take the creatures away
}; // SIZE(t_ownable_garrisonable_adv_object, 0xf0)

#endif
