#include "precompiled.h"

#include "material_display.h"

#include <string>

#include "abbreviate_number.h"
#include "bitmap_layer_window.h"
#include "font.h"
#include "interface_help.h"
#include "material_keywords.h"
#include "player.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "va.h"

VA(0x0078fda0, 0x5a1)
void t_material_display::init(t_cached_ptr<t_bitmap_group> bitmaps, t_player* player, t_screen_point origin,
                              t_window* parent)
{
	std::string           name;
	t_help_block const&   help = get_help_block("material_display");
	t_bitmap_layer const* layer;
	int                   i;

	m_player = player;
	for (i = 0; i < k_material_count; i++)
	{
		if (m_visible_materials.test(i))
		{
			layer = bitmaps->find(k_material_keyword[i]);
			if (layer == 0)
				continue;
			m_icons[i] = new t_bitmap_layer_window(layer, -origin, parent, true);
			set_help(m_icons[i].get(), help, k_material_keyword[i]);
			if (!m_is_visible)
				m_icons[i]->set_visible(false);

			name = k_material_keyword[i];
			name += "_number";
			layer = bitmaps->find(name);
			if (layer == 0)
				continue;

			t_screen_rect rect = layer->get_rect() - origin;

			m_numbers[i] = new t_text_window(get_font(rect.height()), rect, parent, "", t_pixel_24(0, 0, 0), false, false);
			if (!m_is_visible)
				m_numbers[i]->set_visible(false);
			m_numbers[i]->set_drop_shadow(true, t_pixel_24(200, 200, 200));
			set_help(m_numbers[i].get(), help, k_material_keyword[i]);
			m_numbers[i]->set_center_horizontal(true);
		}
	}
	update();
}

VA(0x00790350, 0x82)
void t_material_display::set_material_visible(t_material material, bool visible)
{
	m_visible_materials.set(material, visible);
	if (m_is_visible)
	{
		if (m_icons[material] != 0)
			m_icons[material]->set_visible(visible);
		if (m_numbers[material] != 0)
			m_numbers[material]->set_visible(visible);
	}
}

VA(0x007903e0, 0x6b)
void t_material_display::set_visible(bool visible)
{
	if (visible == m_is_visible)
		return;
	m_is_visible = visible;
	for (int i = 0; i < k_material_count; i++)
	{
		if (!m_visible_materials[i])
			continue;
		if (m_icons[i] != 0)
			m_icons[i]->set_visible(m_is_visible);
		if (m_numbers[i] != 0)
			m_numbers[i]->set_visible(m_is_visible);
	}
}

VA(0x00790450, 0x144)
void t_material_display::update()
{
	t_material_array const& funds = m_player->get_funds();

	for (int i = 0; i < k_material_count; i++)
	{
		if (m_visible_materials.test(i))
		{
			t_text_window* number = m_numbers[i].get();

			if (number == 0)
				continue;

			t_font& font = *number->get_font();
			int     width = number->get_width();

			number->set_text(abbreviate_number(funds[i], font, width));
		}
	}
}
