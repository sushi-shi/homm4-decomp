// Something on the battlefield that does not move: an obstacle, a part of a castle, a shadow.
//
// Evidence: partial. The vftables 0x00982C0C and 0x00982CB4 give the functions, the constructor 0x00876520 gets 0xa8
// bytes in set_shadow (0x005F4220).
#ifndef STATIONARY_COMBAT_OBJECT_H
#define STATIONARY_COMBAT_OBJECT_H

#include "abstract_combat_object.h"
#include "idle_processor.h"
#include "obstacle_type.h"

class t_battlefield;
class t_combat_object_model_cache;
class t_compound_object;

class t_stationary_combat_object : public t_abstract_combat_object, public t_idle_processor
{
public:
	t_stationary_combat_object(t_battlefield& battlefield, t_combat_object_model_cache const& model, bool unknown);
	t_stationary_combat_object(t_battlefield& battlefield, t_compound_object* object);
	virtual ~t_stationary_combat_object();

	virtual bool                 blocks_movement() const;
	virtual bool                 can_be_attacked() const;
	virtual void                 draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const;
	virtual t_attackable_object* get_attackable_object();
	virtual t_compound_object*   get_compound_object() const;
	virtual int                  get_depth() const;
	virtual int                  get_footprint_size() const;
	virtual int                  get_height() const;
	virtual t_combat_object_type get_object_type() const;
	virtual t_screen_rect        get_rect() const;
	virtual t_screen_rect        get_rect(unsigned long time) const;
	virtual t_screen_rect        get_shadow_rect() const;
	virtual t_screen_rect        get_shadow_rect(unsigned long time) const;
	virtual bool                 hinders_movement() const;
	virtual bool                 hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool                 is_animated() const;
	virtual bool                 is_permanent() const;
	virtual bool                 is_underlay() const;
	virtual bool                 needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual bool                 obscures_vision() const;
	virtual void                 on_removed();
	virtual void                 place_during_read(t_battlefield& battlefield);
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;

	t_obstacle_type get_obstacle_type() const;
	int get_id() const
	{
		return m_id;
	}

protected:
	virtual void on_idle();

	unsigned char m_unknown_80[0x28];
	int           m_id; // names it for the other player of a network game
};

#endif
