// An object of the editor's map that would move in the game: an army. Here it stands and waits,
// and looks to the east.
#ifndef EDITOR_ADV_ACTOR_H
#define EDITOR_ADV_ACTOR_H

#include "fixed_ints.h"
#include "abstract_adv_actor.h"
#include "editor_adv_object.h"

class t_editor_adv_actor : public t_editor_adv_object, public t_abstract_adv_actor
{
public:
	using t_abstract_adv_actor::accept;
	virtual void accept(t_editor_adv_object_visitor& visitor);
	virtual void accept(t_editor_adv_object_visitor& visitor) const;
	virtual void draw_shadow_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                             t_screen_point const& point) const;
	virtual void draw_shadow_to(u32 time, t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual t_screen_rect get_shadow_rect() const;
	virtual t_screen_rect get_shadow_rect(u32 time) const;

private:
	virtual bool do_animates() const;
	virtual void do_draw_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                         t_screen_point const& point, i32 opacity) const;
	virtual void do_draw_to(u32 time, t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual t_screen_rect do_get_rect() const;
	virtual t_screen_rect do_get_rect(u32 time) const;
	virtual bool          do_hit_test(u32 time, t_screen_point const& point) const;
	virtual bool          do_needs_redrawing(u32 old_time, u32 new_time) const;

	i32 get_frame(u32 time) const;
};

#endif
