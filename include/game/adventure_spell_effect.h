// What a spell of the adventure map shows on it.
//
// Evidence: the type information has the bases, and the constructors the sizes. The names
// of the members are ours.
#ifndef ADVENTURE_SPELL_EFFECT_H
#define ADVENTURE_SPELL_EFFECT_H

#include <assert.h>

#include "adventure_object.h"
#include "cached_ptr.h"
#include "footprint.h"
#include "idle_processor.h"

class t_animation;
class t_army;

// It stands on the map only while run_modal() runs, at the place of the object
// that the spell meets.
class t_adventure_spell_effect : public t_adventure_object, private t_footprint
{
public:
	t_adventure_spell_effect(t_adventure_object const& object, bool is_underlay);

	virtual void                                 accept(t_abstract_adv_object_visitor& visitor);
	virtual void                                 accept(t_abstract_adv_object_visitor& visitor) const;
	virtual bool                                 animates() const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void               draw_shadow_to(unsigned long time, t_screen_rect const& clip,
	                                          t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void               draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                                            t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point,
	                                            int opacity) const;
	virtual void               draw_to(unsigned long time, t_screen_rect const& clip,
	                                   t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const = 0;
	virtual t_footprint const& get_footprint() const;
	virtual std::string        get_name() const;
	virtual t_screen_rect      get_rect() const = 0;
	virtual t_screen_rect      get_rect(unsigned long time) const;
	virtual t_screen_rect      get_shadow_rect() const;
	virtual t_screen_rect      get_shadow_rect(unsigned long time) const;
	virtual int                get_subimage_count() const;
	virtual int                get_subimage_depth_offset(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage, unsigned long time) const;
	virtual bool               hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool               needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual void               run_modal(); // returns when the effect is finished
	virtual bool               subimage_animates(int subimage) const;
	virtual bool               subimage_is_underlay(int subimage) const;
	virtual bool               subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const;
	virtual bool               write_object(std::streambuf& stream) const;

	void finish()
	{
		assert(!m_done);
		m_done = true;
	}

private:
	virtual t_map_point_2d get_size() const;
	virtual bool           is_cell_flat(t_map_point_2d const& point) const;
	virtual bool           is_cell_impassable(t_map_point_2d const& point) const;
	virtual bool           is_left_edge_trigger(t_map_point_2d const& point) const;
	virtual bool           is_right_edge_trigger(t_map_point_2d const& point) const;
	virtual bool           is_trigger_cell(t_map_point_2d const& point) const;

	bool                      m_done;
	t_adventure_object const& m_object;
	bool                      m_underlay; // drawn below the objects
};

class t_adventure_animation_spell_effect : public t_adventure_spell_effect, private t_idle_processor
{
public:
	t_adventure_animation_spell_effect(t_adventure_object const& object, bool is_underlay, t_cached_ptr<t_animation> animation);

	virtual void          draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual t_screen_rect get_rect() const;
	virtual void          run_modal();

private:
	virtual void on_idle();

	t_cached_ptr<t_animation> m_animation;
	int                       m_frame;
	unsigned long             m_start_time;
}; // SIZE(t_adventure_animation_spell_effect, 0x8c)

class t_adv_magic_resistance_effect : public t_adventure_animation_spell_effect
{
public:
	t_adv_magic_resistance_effect(t_army const& army);

private:
	static t_cached_ptr<t_animation> get_animation();
}; // SIZE(t_adv_magic_resistance_effect, 0x8c)

class t_adv_mire_effect : public t_adventure_animation_spell_effect
{
public:
	t_adv_mire_effect(t_army const& army);

private:
	static t_cached_ptr<t_animation> get_animation();
}; // SIZE(t_adv_mire_effect, 0x8c)

#endif
