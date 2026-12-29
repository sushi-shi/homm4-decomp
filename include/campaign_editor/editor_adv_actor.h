// An object of the editor's map that would move in the game: an army. Here it stands and waits,
// and looks to the east.
//
// Evidence: the editor table at 0x73ee54 and the actor table at 0x73ee24 precede the
// t_abstract_adv_object table at 0x73eda4, at offset 0x18. Each timed drawing operation
// contains the frame calculation. Its helper name is inferred.
#ifndef EDITOR_ADV_ACTOR_H
#define EDITOR_ADV_ACTOR_H

#include "abstract_adv_actor.h"
#include "editor_adv_object.h"

class t_editor_adv_actor : public t_editor_adv_object, public t_abstract_adv_actor
{
public:
	using t_abstract_adv_actor::accept;
	virtual void accept(t_editor_adv_object_visitor& visitor);
	virtual void accept(t_editor_adv_object_visitor& visitor) const;
	virtual void draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                            t_screen_point const& point) const;
	virtual void draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_screen_rect get_shadow_rect() const;
	virtual t_screen_rect get_shadow_rect(unsigned long time) const;

private:
	virtual bool do_animates() const;
	virtual void do_draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                        t_screen_point const& point, int opacity) const;
	virtual void do_draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_screen_rect do_get_rect() const;
	virtual t_screen_rect do_get_rect(unsigned long time) const;
	virtual bool          do_hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool          do_needs_redrawing(unsigned long old_time, unsigned long new_time) const;

	int get_frame(unsigned long time) const;
}; // SIZE(t_editor_adv_actor, 0x1c)

#endif
