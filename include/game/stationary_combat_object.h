// Something on the battlefield that does not move: an obstacle, a part of a castle, a shadow.
//
// Evidence: the vftables 0x00982c24, 0x00982c0c and 0x00982cb4 give the functions, the constructor
// 0x008766f0 the layout of 0xa8 bytes.
#ifndef STATIONARY_COMBAT_OBJECT_H
#define STATIONARY_COMBAT_OBJECT_H

#include "abstract_combat_object.h"
#include "cached_ptr.h"
#include "combat_object_model_cache.h"
#include "compound_object.h"
#include "counted_ptr.h"
#include "idle_processor.h"
#include "obstacle_type.h"

class t_attackable_object;
class t_battlefield;
class t_compound_object_model;
class t_object_segment;

// The numbers of the objects of a battlefield begin with 1. The name is ours.
int const k_no_stationary_object_id = 0;

class t_stationary_combat_object : public t_abstract_combat_object, public t_idle_processor
{
public:
	t_stationary_combat_object(t_battlefield& battlefield) // for a saved game
		: t_abstract_combat_object(&battlefield), t_idle_processor(1, k_minimum_idle_delay), m_battlefield(battlefield),
		  m_id(k_no_stationary_object_id)
	{
	}
	t_stationary_combat_object(t_battlefield& battlefield, t_combat_object_model_cache const& cache, bool has_id);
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
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual void                 place_during_read(t_battlefield& battlefield);
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;

	bool            can_be_destroyed() const;
	t_obstacle_type get_obstacle_type() const;
	long            get_id() const
	{
		return m_id;
	}
	int  get_frame() const
	{
		return m_frame;
	}
	void increment_frame();
	void set_frame(int frame);
	void set_segment(t_counted_ptr<t_object_segment> segment)
	{
		m_segment = segment;
	}

	virtual void on_idle();

protected:
	t_battlefield&                        m_battlefield;
	int                                   m_frame;
	t_cached_ptr<t_compound_object_model> m_model;
	std::string                           m_model_name;
	t_counted_ptr<t_compound_object>      m_compound_object; // NULL for one that stands alone, such as a shadow
	t_counted_ptr<t_object_segment>       m_segment;
	unsigned long                         m_id; // names it for the other player of a network game
}; // SIZE(t_stationary_combat_object, 0xa8)

#endif
