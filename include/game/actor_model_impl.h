// The member functions of t_actor_model, for the units that have an instance of it.
#ifndef ACTOR_MODEL_IMPL_H
#define ACTOR_MODEL_IMPL_H

#include <assert.h>

#include "actor_model.h"
#include "actor_sequence.h"
#include "bitmap_layer.h"

template <class t_definition>
t_actor_model<t_definition>::t_actor_model(t_cached_ptr<t_definition> definition)
	: m_definition(definition)
{
}

template <class t_definition>
void t_actor_model<t_definition>::draw_to(t_bitmap_layer const* layer, t_abstract_bitmap<unsigned short>& bitmap,
                                          t_screen_point const& point, int opacity) const
{
	layer->draw_to(bitmap, adjust_outgoing(point), opacity);
}

template <class t_definition>
void t_actor_model<t_definition>::draw_to(t_bitmap_layer const* layer, t_screen_rect const& rect,
                                          t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                          int opacity) const
{
	layer->draw_to(adjust_incoming(rect), bitmap, adjust_outgoing(point), opacity);
}

template <class t_definition>
void t_actor_model<t_definition>::draw_to(t_action_id action, t_direction direction, int frame,
                                          t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                          int opacity) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	if (sequence.get() != NULL)
		sequence->draw_to(frame, bitmap, adjust_outgoing(point), opacity);
}

template <class t_definition>
void t_actor_model<t_definition>::draw_to(t_action_id action, t_direction direction, int frame, t_screen_rect const& rect,
                                          t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                          int opacity) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	if (sequence.get() != NULL)
		sequence->draw_to(frame, adjust_incoming(rect), bitmap, adjust_outgoing(point), opacity);
}

template <class t_definition>
void t_actor_model<t_definition>::draw_shadow_to(t_action_id action, t_direction direction, int frame,
                                                 t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                                 int opacity) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	if (sequence.get() != NULL)
		sequence->draw_shadow_to(frame, bitmap, adjust_outgoing(point), opacity);
}

template <class t_definition>
void t_actor_model<t_definition>::draw_shadow_to(t_action_id action, t_direction direction, int frame,
                                                 t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
                                                 t_screen_point const& point, int opacity) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	if (sequence.get() != NULL)
		sequence->draw_shadow_to(frame, adjust_incoming(rect), bitmap, adjust_outgoing(point),
		                         opacity);
}

template <class t_definition>
t_definition const& t_actor_model<t_definition>::get_definition() const
{
	return *m_definition;
}

template <class t_definition>
int t_actor_model<t_definition>::get_footprint_size() const
{
	return m_definition->get_footprint_size();
}

template <class t_definition>
int t_actor_model<t_definition>::get_frames_per_second(t_action_id action) const
{
	return m_definition->get_frames_per_second(action);
}

template <class t_definition>
int t_actor_model<t_definition>::get_frame_count(t_action_id action, t_direction direction) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? sequence->get_frame_count() : 0;
}

template <class t_definition>
t_screen_point t_actor_model<t_definition>::get_offset(t_action_id action, t_direction direction) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? adjust_outgoing(sequence->get_offset()) : t_screen_point(0, 0);
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::get_rect(t_action_id action, t_direction direction, int frame) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? adjust_outgoing(sequence->get_rect(frame)) : t_screen_rect(0, 0, 0, 0);
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::get_rect(t_action_id action, t_direction direction) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? adjust_outgoing(sequence->get_rect()) : t_screen_rect(0, 0, 0, 0);
}

template <class t_definition>
t_abstract_cache<t_actor_sequence> t_actor_model<t_definition>::get_sequence_cache(t_action_id action_id,
                                                                                   t_direction direction) const
{
	assert(action_id >= 0 && action_id < k_action_count);
	assert(direction >= 0 && direction < k_direction_count);

	if (!m_sequences[action_id][direction].is_valid())
	{
		std::string const& name = m_definition->get_sequence_name(action_id, direction);
		// The place of a figure on the screen is the upper corner of its footprint. The offset
		// brings the picture down to the middle, where the figure stands:
		//
		//         /\    <- the point
		//        /  \
		//       / @  \  <- y lower, half the height of the footprint
		//       \    /
		//        \  /
		//         \/
		int                y = get_definition().get_footprint_size() * t_definition::k_cell_height >> 1;
		t_screen_point     offset(0, y);

		m_sequences[action_id][direction] = get_cache(name, offset);
	}
	return m_sequences[action_id][direction];
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::get_shadow_rect(t_action_id action, t_direction direction, int frame) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? adjust_outgoing(sequence->get_shadow_rect(frame)) : t_screen_rect(0, 0, 0, 0);
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::get_shadow_rect(t_action_id action, t_direction direction) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL ? adjust_outgoing(sequence->get_shadow_rect()) : t_screen_rect(0, 0, 0, 0);
}

template <class t_definition>
bool t_actor_model<t_definition>::has_action(t_action_id action, t_direction direction) const
{
	return !m_definition->get_sequence_name(action, direction).empty();
}

template <class t_definition>
bool t_actor_model<t_definition>::hit_test(t_action_id action, t_direction direction, int frame,
                                           t_screen_point const& point) const
{
	t_cached_ptr<t_actor_sequence> sequence = get_sequence_ptr(action, direction);

	return sequence.get() != NULL && sequence->hit_test(frame, adjust_incoming(point));
}

template <class t_definition>
t_cached_ptr<t_actor_sequence> t_actor_model<t_definition>::get_sequence_ptr(t_action_id action, t_direction direction) const
{
	return get_sequence_cache(action, direction).get();
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::adjust_incoming(t_screen_rect const& rect) const
{
	return rect - m_definition->get_offset();
}

template <class t_definition>
t_screen_point t_actor_model<t_definition>::adjust_incoming(t_screen_point const& point) const
{
	return point - m_definition->get_offset();
}

template <class t_definition>
t_screen_rect t_actor_model<t_definition>::adjust_outgoing(t_screen_rect const& rect) const
{
	return rect + m_definition->get_offset();
}

template <class t_definition>
t_screen_point t_actor_model<t_definition>::adjust_outgoing(t_screen_point const& point) const
{
	return point + m_definition->get_offset();
}

#endif
