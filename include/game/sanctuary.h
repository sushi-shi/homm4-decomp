// A sanctuary, in which an army is safe. It pays 200 gold when it goes in and for each further
// day. Who cannot pay is put out.
//
// Evidence: every function of the class; read (0x0080ba00) and write show that the bytes of the
// players are its only data.
#ifndef SANCTUARY_H
#define SANCTUARY_H

#include "creature_array.h"
#include "owned_adv_object.h"
#include "player_color.h"

class t_sanctuary : public t_owned_adv_object, public t_creature_array
{
public:
	t_sanctuary(std::string const& model_name);

	t_creature_array& get_creatures()
	{
		return *this;
	}
	t_creature_array const& get_creatures() const
	{
		return *this;
	}

	virtual void            activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual t_skill_mastery get_anti_stealth_level() const;
	virtual int             get_version() const;
	virtual void            initialize(t_adventure_map& map);
	virtual bool            is_deleted_by_deletion_marker() const;
	virtual bool            is_triggered_by(t_creature_array const& army) const;
	virtual void            left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void            on_begin_turn();
	virtual void            on_end_turn();
	virtual void            on_event_record_start();
	virtual void            place(t_adventure_map& map, t_adv_map_point const& point);
	virtual void            process_new_day();
	virtual bool            read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void            read_postplacement(t_adventure_map& map);
	virtual void            right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void            set_owner(int player_number);
	virtual void            update_state();
	virtual bool            write(std::streambuf& stream) const;

	virtual void dump_visitors(); // the army leaves

protected:
	virtual int compute_scouting_range() const;

	bool m_paid[k_max_players]; // today, for each player
};

// Its visitors leave by ship.
class t_sea_sanctuary : public t_sanctuary
{
public:
	t_sea_sanctuary(std::string const& model_name);

	virtual void dump_visitors();
	virtual bool is_triggered_by(t_creature_array const& army) const;
};

#endif
