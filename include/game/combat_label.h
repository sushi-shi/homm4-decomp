// The little window with the number of a stack, beside the creature. A hero has bars for the health
// and for the mana instead.
//
// Evidence: the constructor 0x006003d0 and set_creature (0x00600520) give the layout, the size is
// that of operator new in 0x005eb4a0; the names of the functions are those of the debug build.
#ifndef COMBAT_LABEL_H
#define COMBAT_LABEL_H

#include <vector>

#include "abstract_combat_object.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "font.h"
#include "idle_processor.h"
#include "player_color.h"

class t_combat_creature;

class t_combat_label : public t_abstract_combat_object, public t_idle_processor
{
public:
	t_combat_label(t_battlefield& battlefield); // for a saved game
	t_combat_label(t_combat_creature& creature, t_player_color color, double scale);

	virtual void                 draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const;
	virtual void                 draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const;
	virtual bool                 blocks_movement() const;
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
	virtual void                 on_idle();
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual void                 place_during_read(t_battlefield& battlefield);
	virtual bool                 read(t_combat_reader& reader);
	virtual bool                 write(t_combat_writer& writer) const;

	t_map_point_3d compute_position(bool avoids_others) const;
	void           set_selected(bool selected)
	{
		m_is_selected = selected;
	}

private:
	void draw_status_bar(int value, int maximum, t_bitmap_layer const* bar, t_screen_rect const& source,
	                     t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const;
	void set_creature(t_combat_creature const* creature, t_player_color color, double scale);
	void set_frame(int frame);

	t_combat_creature const*     m_creature;
	t_battlefield&               m_battlefield;
	t_cached_ptr<t_bitmap_group> m_bitmaps; // in the color of the player
	int                          m_layer;   // of the picture that is shown now
	unsigned short               m_text_color;
	int                          m_frame;
	t_cached_ptr<t_font>         m_font;
	std::vector<int>             m_frames[2];      // the layers, for a creature that is not selected and for one that is
	t_cached_ptr<t_bitmap_group> m_status_bitmaps; // for a hero, who has bars instead of a number
	t_bitmap_layer const*        m_background;
	t_bitmap_layer const*        m_health_bar;
	t_screen_point               m_status_offset;
	t_bitmap_layer const*        m_mana_bar;
	t_screen_point               m_offset; // puts the middle of the picture at the position
	bool                         m_is_selected;
	t_screen_rect                m_text_rect;
}; // SIZE(t_combat_label, 0xf8)

#endif
