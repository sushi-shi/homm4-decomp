// The pictures of something that moves, for every action and direction.
//
// Evidence: the member functions stand in the order of the explicit instance at 0x005d6ab0. No unit
// but those of the two instances has a copy of one, so their bodies were not to be seen here: they
// stand in actor_model_impl.h.
#ifndef ACTOR_MODEL_H
#define ACTOR_MODEL_H

#include <string>

#include "cached_ptr.h"
#include "direction.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_actor_sequence;
class t_bitmap_layer;

template <class t_pixel> class t_abstract_bitmap;

class t_actor_model_base
{
public:
	virtual ~t_actor_model_base(); // stands in adv_actor_model

protected:
	virtual t_abstract_cache<t_actor_sequence> get_cache(std::string const& name, t_screen_point const& offset) const = 0;
};

template <class t_definition>
class t_actor_model : public t_actor_model_base
{
public:
	typedef typename t_definition::t_action_id t_action_id;

	enum
	{
		k_action_count = t_definition::k_action_count
	};

	t_actor_model(t_cached_ptr<t_definition> definition);

	void draw_to(t_action_id action, t_direction direction, int frame, t_screen_rect const& rect,
	             t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const;
	void draw_to(t_action_id action, t_direction direction, int frame, t_abstract_bitmap<unsigned short>& bitmap,
	             t_screen_point const& point, int opacity) const;
	// A layer in place of that of a sequence, for example one with other colors. The
	// point is that of the actor.
	void draw_to(t_bitmap_layer const* layer, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	             t_screen_point const& point, int opacity) const;
	void draw_to(t_bitmap_layer const* layer, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
	             int opacity) const;
	void draw_shadow_to(t_action_id action, t_direction direction, int frame, t_screen_rect const& rect,
	                    t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point, int opacity) const;
	void draw_shadow_to(t_action_id action, t_direction direction, int frame, t_abstract_bitmap<unsigned short>& bitmap,
	                    t_screen_point const& point, int opacity) const;

	t_definition const& get_definition() const;
	int                 get_footprint_size() const;
	int                 get_frames_per_second(t_action_id action) const;
	// 0 if there are no pictures.
	int                                get_frame_count(t_action_id action, t_direction direction) const;
	t_screen_point                     get_offset(t_action_id action, t_direction direction) const;
	t_screen_rect                      get_rect(t_action_id action, t_direction direction) const;
	t_screen_rect                      get_rect(t_action_id action, t_direction direction, int frame) const;
	t_abstract_cache<t_actor_sequence> get_sequence_cache(t_action_id action_id, t_direction direction) const;
	t_screen_rect                      get_shadow_rect(t_action_id action, t_direction direction) const;
	t_screen_rect                      get_shadow_rect(t_action_id action, t_direction direction, int frame) const;
	bool                               has_action(t_action_id action, t_direction direction) const;
	bool hit_test(t_action_id action, t_direction direction, int frame, t_screen_point const& point) const;

protected:
	virtual t_cached_ptr<t_actor_sequence> get_sequence_ptr(t_action_id action, t_direction direction) const;

private:
	// From the place of the actor to that of its pictures, and back.
	t_screen_point adjust_incoming(t_screen_point const& point) const;
	t_screen_rect  adjust_incoming(t_screen_rect const& rect) const;
	t_screen_point adjust_outgoing(t_screen_point const& point) const;
	t_screen_rect  adjust_outgoing(t_screen_rect const& rect) const;

	mutable t_abstract_cache<t_actor_sequence> m_sequences[k_action_count][k_direction_count];
	t_cached_ptr<t_definition>                 m_definition;
};

#endif
