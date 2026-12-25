#include "precompiled.h"

#include "creature_icon_window.h"

#include "abstract_creature.h"
#include "bitmap_layer_cache_window.h"
#include "creature_select_window.h"

#include "va.h"

VA(0x0064ddb0, 0x2c6)
t_creature_icon_window::t_creature_icon_window(t_screen_rect const& rect, t_window* parent,
                                               t_abstract_creature const* creature, bool as_living)
	: t_window(t_screen_rect(rect.left, rect.top, rect.left, rect.top), k_invisible, parent)
{
	t_screen_point point;

	m_bitmaps = k_creature_select_bitmaps.get();
	m_size = rect.height();

	t_bitmap_layer const* ring = m_bitmaps->find("ring_released");

	point = m_bitmaps->find("hero_icon")->get_rect().top_left() - ring->get_rect().top_left();
	m_portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), point, this, false);

	t_window* ring_window = new t_bitmap_layer_window(ring, t_screen_point(0, 0), this, false); // the parent keeps it

	set_size_from_children();
	if (creature != 0)
		set_creature(creature, as_living);
}

VA(0x0064e0a0, 0x119)
void t_creature_icon_window::clear_creature()
{
	m_portrait->set_help_balloon_text("");
	m_portrait->set_bitmap(t_cached_ptr<t_bitmap_layer>(), false);
}

VA(0x0064e1c0, 0x1ca)
void t_creature_icon_window::set_creature(t_abstract_creature const* creature, bool as_living)
{
	t_cached_ptr<t_bitmap_layer> portrait;

	portrait = creature->get_portrait(m_size, as_living);
	m_portrait->set_bitmap(portrait, false);
	m_portrait->set_help_balloon_text(creature->get_name(false, -1));
}
