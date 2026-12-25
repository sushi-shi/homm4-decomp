// The part of an army dialog that shows everything about one creature or hero.
#ifndef CREATURE_DETAIL_DISPLAY_H
#define CREATURE_DETAIL_DISPLAY_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "screen_point.h"
#include "skill_icon.h"
#include "text_window.h"
#include "window.h"

#include <string>

class t_creature;
class t_creature_array_window;
class t_external_string;
class t_hero;
class t_luck_icon_window;
class t_morale_icon_window;

extern t_external_string const k_text_hero_level; // with %level and %class_name
extern t_external_string const k_text_movement;

class t_creature_detail_display
{
public:
	enum
	{
		k_skill_icon_count = 8
	};

	// The layers of the bitmap group tell the places. The icons can have another parent; an
	// origin is that of the parent.
	void create(t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent, t_screen_point origin, t_window* icon_parent,
	            t_screen_point icon_origin);
	void select_creature(t_creature_array_window* window, int slot); // shows nothing if nobody is there
	void set_boat(bool is_boat)
	{
		m_is_boat = is_boat;
	}

protected:
	// The height of the text is that of the layer if none is given. 0 without a layer.
	t_text_window* create_text(std::string name, std::string text, int height);
	t_text_window* create_text(std::string name, std::string label_name, std::string label, int height);
	void           set_skills(t_creature const& creature);
	void           set_skills(t_hero const& hero);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_counted_ptr<t_text_window> m_damage_text;
	t_counted_ptr<t_text_window> m_health_text;
	t_luck_icon_window*          m_luck_icon;
	t_counted_ptr<t_text_window> m_spell_points_text;
	t_morale_icon_window*        m_morale_icon;
	t_counted_ptr<t_text_window> m_movement_text;
	t_counted_ptr<t_text_window> m_name_text;
	t_counted_ptr<t_skill_icon>  m_skill_icons[k_skill_icon_count];
	t_counted_ptr<t_text_window> m_class_text;
	bool                         m_is_boat;
	t_counted_ptr<t_window>      m_parent;
	t_screen_point               m_origin;
}; // SIZE(t_creature_detail_display, 0x58)

#endif
