// The objects of the adventure map that move.
#ifndef ACTOR_H
#define ACTOR_H

#include "fixed_ints.h"
#include "abstract_adv_actor.h"
#include "adv_actor_action.h"
#include "adventure_object.h"
#include "cached_ptr.h"
#include "direction.h"
#include "screen_point.h"

class t_actor_sequence;

class t_actor : public t_abstract_adv_actor, public t_adventure_object
{
public:
	t_actor();

	virtual void           draw_shadow_to(u32 time, t_screen_rect const& clip,
                                       t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual void           draw_shadow_to(u32 time, t_abstract_bitmap<u16>& destination,
                                       t_screen_point const& point) const;
	virtual t_screen_point get_frame_offset() const;
	virtual t_screen_rect  get_shadow_rect() const;
	virtual t_screen_rect  get_shadow_rect(u32 time) const;
	virtual bool           is_actor() const;
	virtual bool           read(std::streambuf& stream, i32 version);
	virtual bool           write_object(std::streambuf& stream) const;

	t_adv_actor_action_id get_action() const
	{
		return m_action;
	}
	t_direction get_direction() const
	{
		return m_direction;
	}
	i32 get_frame() const
	{
		return m_frame;
	}
	i32 get_frame(u32 time) const;
	i32 get_frame_count() const
	{
		return m_frame_count;
	}
	i32 get_frame_delay() const // in milliseconds
	{
		return m_frame_delay;
	}
	bool has_action(t_adv_actor_action_id action) const; // in the present direction
	void set_action(t_adv_actor_action_id action);
	void set_direction(t_direction direction);
	void set_frame(i32 frame);
	void set_frame_offset(t_screen_point const& offset);
	void turn_to(t_direction direction);

protected:
	virtual void on_model_changed();

private:
	virtual bool do_animates() const;
	virtual void do_draw_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                         t_screen_point const& point, i32 opacity) const;
	virtual void do_draw_to(u32 time, t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual t_screen_rect do_get_rect() const;
	virtual t_screen_rect do_get_rect(u32 time) const;
	virtual bool          do_hit_test(u32 time, t_screen_point const& point) const;
	virtual bool          do_needs_redrawing(u32 old_time, u32 new_time) const;
	virtual bool          do_visible_through_obstacles() const;

	t_adv_actor_action_id          m_action;
	t_cached_ptr<t_actor_sequence> m_sequence;
	i32                            m_frame;
	i32                            m_frame_delay; // in milliseconds
	i32                            m_frame_count;
	t_screen_point                 m_frame_offset;
	t_direction                    m_direction;
	i32                            m_frame_time; // from which the frames count: the last change of action or direction
};

#endif
