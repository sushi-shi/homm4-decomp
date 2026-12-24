// The little window with the number of a stack, beside the creature.
//
// Evidence: partial. The constructor 0x006003D0 shows the base classes and calls set_label of the creature, compute_position
// (0x00601840) tells the member that holds the creature; the size is that of operator new in 0x005EB4A0.
#ifndef COMBAT_LABEL_H
#define COMBAT_LABEL_H

#include "abstract_combat_object.h"
#include "idle_processor.h"
#include "player_color.h"

class t_combat_creature;

class t_combat_label : public t_abstract_combat_object, public t_idle_processor
{
public:
	t_combat_label(t_battlefield& battlefield); // for a saved game
	t_combat_label(t_combat_creature& creature, t_player_color color, double scale);
	virtual ~t_combat_label();

	virtual void                 draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const;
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
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;

	t_map_point_3d compute_position(bool moved) const;
	void           set_selected(bool selected);

protected:
	virtual void on_idle();

	t_combat_creature* m_creature;
	unsigned char      m_unknown_80[0x78];
};

#endif
