// Lays colors over cells of the battlefield: over the ground, and below the creatures.
//
// Evidence: a class of Complete, which the debug map does not have. The Mac version names the
// class; the names of its own members are ours. The constructor 0x005e79a0 and the virtual
// functions at 0x009822ac. The table of the Mac version has functions of this class for on_placed
// and on_removed too, which Complete folds with those of the base class.
#ifndef COMBAT_AREA_SHADER_H
#define COMBAT_AREA_SHADER_H

#include "abstract_combat_object.h"
#include "bitmap_layer.h"
#include "owned_ptr.h"
#include "screen_point.h"

class t_combat_area_shader_map;

class t_combat_area_shader : public t_abstract_combat_object
{
public:
	t_combat_area_shader(t_battlefield* battlefield);
	virtual ~t_combat_area_shader();

	virtual bool                 blocks_movement() const;
	virtual void                 draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual int                  get_depth() const;
	virtual int                  get_footprint_size() const;
	virtual int                  get_height() const;
	virtual t_combat_object_type get_object_type() const;
	virtual t_screen_rect        get_rect() const;
	virtual t_screen_rect        get_rect(unsigned long time) const;
	virtual t_screen_rect        get_shadow_rect() const;
	virtual t_screen_rect        get_shadow_rect(unsigned long time) const;
	virtual bool                 hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool                 is_animated() const;
	virtual bool                 is_underlay() const;
	virtual bool                 needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual void                 place_during_read(t_battlefield& battlefield);
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;

	void clear(t_battlefield& battlefield);
	void set_area(t_combat_area_shader_map const& map, t_battlefield& battlefield);

private:
	t_owned_ptr<t_bitmap_layer> m_layer; // 0 if no cell has a color
	// Dead in retail (never used): the constructor clears these eight bytes. That they are a point
	// is a guess, and the debug build does not have the class.
	t_screen_point m_unknown_64;
}; // SIZE(t_combat_area_shader, 0x6c)

#endif
