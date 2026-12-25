// An object of the battlefield with the moving pictures of a model: a creature, a missile or a
// cloud.
//
// Evidence: partial. The virtual functions stand in the order of the table 0x00982540 of
// t_combat_creature, the members come from the constructor 0x005d5060, the setters behind it
// and the reader 0x005d5c90.
#ifndef COMBAT_ACTOR_H
#define COMBAT_ACTOR_H

#include <assert.h>

#include "abstract_combat_object.h"
#include "cached_ptr.h"
#include "combat_actor_action.h"
#include "counted_ptr.h"
#include "direction.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_actor_sequence;
class t_bitmap_layer;
class t_combat_actor_model;
class t_counted_idle_processor;

// With these the colors are those of the model. Less is grayer or darker.
int const k_normal_saturation = 256;
int const k_normal_brightness = 256;

class t_combat_actor : public t_abstract_combat_object
{
public:
	t_combat_actor(t_battlefield* battlefield);
	t_combat_actor(t_battlefield* battlefield, t_cached_ptr<t_combat_actor_model> model, t_combat_actor_action_id action,
	               t_direction direction);
	virtual ~t_combat_actor();

	virtual bool          blocks_movement() const;
	virtual void          draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void          draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void          draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                              t_screen_point const& position) const;
	virtual void          draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const;
	virtual int           get_footprint_size() const;
	virtual int           get_height() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(unsigned long time) const;
	virtual t_screen_rect get_shadow_rect() const;
	virtual t_screen_rect get_shadow_rect(unsigned long time) const;
	virtual bool          hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool          is_animated() const;
	virtual bool          is_permanent() const;
	virtual bool          is_underlay() const;
	virtual bool          needs_redrawing(unsigned long old_time, unsigned long new_time) const;

	void                               enable_shadow(bool enabled)
	{
		m_is_shadow_enabled = enabled;
	}
	t_counted_ptr<t_counted_idle_processor> get_animation() const
	{
		return m_animation;
	}
	t_map_point_3d                     get_body_center() const;
	int                                get_brightness() const
	{
		return m_brightness;
	}
	t_combat_actor_action_id           get_current_action() const
	{
		return m_current_action;
	}
	t_abstract_cache<t_actor_sequence> get_cache(t_combat_actor_action_id action, t_direction direction) const;
	t_direction                        get_current_direction() const
	{
		return m_current_direction;
	}
	int get_current_frame_num() const
	{
		return m_current_frame;
	}
	int            get_frame_count() const;
	int            get_frame_count(t_combat_actor_action_id action) const;
	int            get_frames_per_second() const;
	int            get_frames_per_second(t_combat_actor_action_id action) const;
	int            get_hue_delta() const
	{
		return m_hue_delta;
	}
	int            get_key_frame(t_combat_actor_action_id action) const;
	t_map_point_3d get_missile_offset() const; // where the missile starts on the battlefield; the model has the offset alone
	t_combat_actor_model const& get_model() const;
	int                         get_postwalk_distance() const;
	int                         get_prewalk_distance() const;
	int                         get_saturation() const
	{
		return m_saturation;
	}
	t_map_point_3d get_spell_origin() const;
	int            get_walk_distance() const;
	bool           has_action(t_combat_actor_action_id action, t_direction direction) const;
	bool           has_action(t_combat_actor_action_id action) const
	{
		return has_action(action, m_current_direction);
	}
	void           set_animation(t_counted_idle_processor* animation);
	void           set_color(int hue, int hue_amount, int saturation, int brightness);
	void           set_current_action(t_combat_actor_action_id action, int frame = 0);
	void           set_current_direction(t_direction direction);
	void           set_current_frame_num(int frame);
	void           set_model(t_cached_ptr<t_combat_actor_model> model);
	void           set_saturation(int saturation);

protected:
	void         initialize();
	virtual bool read(t_combat_reader& reader);
	virtual bool write(t_combat_writer& writer) const;

	t_counted_ptr<t_counted_idle_processor> m_animation;
	int                                     m_brightness; // k_normal_brightness for the colors of the model
	t_combat_actor_action_id                m_current_action;
	t_direction                             m_current_direction;
	int                                     m_current_frame;
	t_owned_ptr<t_bitmap_layer>             m_adjusted_frame; // the current one in other colors, 0 for the colors of the model
	t_screen_point                          m_adjusted_frame_offset;
	int                                     m_hue_delta; // 0 for the colors of the model
	int                                     m_hue;
	t_cached_ptr<t_combat_actor_model>      m_model;
	int                                     m_saturation; // k_normal_saturation for the colors of the model
	bool                                    m_is_shadow_enabled;
}; // SIZE(t_combat_actor, 0x98)

// One that lives only for a short time: it does not go into a saved game.
class t_unsaved_combat_actor : public t_combat_actor
{
public:
	t_unsaved_combat_actor(t_battlefield* battlefield, t_cached_ptr<t_combat_actor_model> model, t_combat_actor_action_id action,
	                       t_direction direction)
		: t_combat_actor(battlefield, model, action, direction)
	{
	}

	virtual t_combat_object_type get_object_type() const;
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;
}; // SIZE(t_unsaved_combat_actor, 0x98)

#endif
