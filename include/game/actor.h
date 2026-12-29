// The objects of the adventure map that move.
//
// Evidence: as for adventure_object.h; the constructor (0x0041a880) and t_actor::read (0x0041b490)
// fix the members.
#ifndef ACTOR_H
#define ACTOR_H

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

	virtual void           draw_shadow_to(unsigned long time, t_screen_rect const& clip,
	                                      t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void           draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                                      t_screen_point const& point) const;
	virtual t_screen_point get_frame_offset() const;
	virtual t_screen_rect  get_shadow_rect() const;
	virtual t_screen_rect  get_shadow_rect(unsigned long time) const;
	virtual bool           is_actor() const;
	virtual bool           read(std::streambuf& stream, int version);
	virtual bool           write_object(std::streambuf& stream) const;

	t_adv_actor_action_id get_action() const
	{
		return m_action;
	}
	t_direction get_direction() const
	{
		return m_direction;
	}
	int get_frame() const
	{
		return m_frame;
	}
	int get_frame(unsigned long time) const;
	int get_frame_count() const
	{
		return m_frame_count;
	}
	int get_frame_delay() const // in milliseconds
	{
		return m_frame_delay;
	}
	bool has_action(t_adv_actor_action_id action) const; // in the present direction
	void set_action(t_adv_actor_action_id action);
	void set_direction(t_direction direction);
	void set_frame(int frame);
	void set_frame_offset(t_screen_point const& offset);
	void turn_to(t_direction direction);

protected:
	virtual void on_model_changed();

private:
	virtual bool do_animates() const;
	virtual void do_draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                        t_screen_point const& point, int opacity) const;
	virtual void do_draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_screen_rect do_get_rect() const;
	virtual t_screen_rect do_get_rect(unsigned long time) const;
	virtual bool          do_hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool          do_needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual bool          do_visible_through_obstacles() const;

	t_adv_actor_action_id          m_action;
	t_cached_ptr<t_actor_sequence> m_sequence;
	int                            m_frame;
	int                            m_frame_delay; // in milliseconds
	int                            m_frame_count;
	t_screen_point                 m_frame_offset;
	t_direction                    m_direction;
	int                            m_frame_time; // from which the frames count: the last change of action or direction
};

#endif
