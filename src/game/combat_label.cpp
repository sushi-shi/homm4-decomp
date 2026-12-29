#include "precompiled.h"
#include "combat_label.h"

#include <map>
#include <string.h>
#include <string>

#include "abbreviate_number.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "bitmap_group_cache.h"
#include "combat_creature.h"
#include "combat_reader.h"
#include "convert_16_bit.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"

int const k_label_delay = 100;    // between two calls of on_idle, in milliseconds
int const k_label_height = 52;    // above the creature
int const k_label_depth = 10000;  // in front of all that stands on the battlefield

namespace
{
	int const k_bitmap_count = 7;

	struct t_bitmap_array
	{
		t_bitmap_group_cache caches[k_bitmap_count]; // by the color of the player
	};

	typedef std::map<double, t_bitmap_array>       t_bitmap_array_map;
	typedef std::map<double, t_bitmap_group_cache> t_cache_map;
}

VA(0x00600100, 0x11e)
t_combat_label::t_combat_label(t_battlefield& battlefield)
	: t_abstract_combat_object(&battlefield), t_idle_processor(0, k_label_delay), m_battlefield(battlefield)
{
}

VA(0x006003d0, 0x14c)
t_combat_label::t_combat_label(t_combat_creature& creature, t_player_color color, double scale)
	: t_abstract_combat_object(&creature.get_battlefield()), t_idle_processor(0, k_label_delay), m_battlefield(creature.get_battlefield())
{
	set_creature(&creature, color, scale);
	creature.set_label(this);
}

VA(0x00600520, 0x8d6)
void t_combat_label::set_creature(t_combat_creature const* creature, t_player_color color, double scale)
{
	static t_bitmap_array_map caches_by_scale;

	t_bitmap_array_map::iterator position = caches_by_scale.find(scale);
	int                          i;

	m_creature = creature;
	if (position == caches_by_scale.end())
	{
		t_bitmap_array bitmaps;
		std::string    name;
		for (i = 0; i < k_bitmap_count; i++)
		{
			name = "icons.combat_labels.";
			name += k_player_color_keyword[i];
			bitmaps.caches[i] = t_bitmap_group_cache(name, scale);
		}
		caches_by_scale.insert(std::make_pair(scale, bitmaps));
		position = caches_by_scale.find(scale);
	}
	m_bitmaps = position->second.caches[color].get();

	static t_cache_map status_caches;

	t_cache_map::iterator status_position = status_caches.find(scale);

	if (status_position == status_caches.end())
	{
		t_bitmap_group_cache cache("icons.combat_labels.health", scale);

		status_position = status_caches.insert(std::make_pair(scale, cache)).first;
	}
	m_status_bitmaps = status_position->second.get();
	m_is_selected = false;
	for (i = 0; i < m_bitmaps->size(); i++)
	{
		if (strnicmp((*m_bitmaps)[i].get_name().c_str(), "frame", 5) == 0)
			m_frames[0].push_back(i);
		if (strnicmp((*m_bitmaps)[i].get_name().c_str(), "selected", 8) == 0)
			m_frames[1].push_back(i);
	}
	m_offset.x = 0;
	m_offset.y = 0;
	m_offset = -get_rect().size() / 2;
	m_text_color = convert_to_16_bit(t_pixel_24(255, 255, 255));
	m_text_rect = m_bitmaps->find("text")->get_rect();
	m_font = get_font(m_text_rect.height());
	m_background = m_status_bitmaps->find("background");
	m_health_bar = m_status_bitmaps->find("health_bar");
	m_mana_bar = m_status_bitmaps->find("mana_bar");
	m_status_offset = m_bitmaps->find("health_bar")->get_rect().top_left();
	set_frame(0);
}

bool t_combat_label::blocks_movement() const
{
	return false;
}

bool t_combat_label::is_animated() const
{
	return true;
}

void t_combat_label::draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                                    t_screen_point const& position) const
{
}

void t_combat_label::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                    t_screen_point const& position) const
{
}

void t_combat_label::set_frame(int frame)
{
	m_frame = frame;
	if (m_frame >= m_frames[m_is_selected].size())
		m_frame = 0;
	m_layer = m_frames[m_is_selected][m_frame];
}

VA(0x00601070, 0x71)
void t_combat_label::on_idle()
{
	t_battlefield& battlefield = m_battlefield;

	battlefield.invalidate(*this);
	set_frame(m_frame + 1);
	battlefield.invalidate(*this);
}

VA(0x006010f0, 0x169)
void t_combat_label::draw_status_bar(int value, int maximum, t_bitmap_layer const* bar, t_screen_rect const& source,
                                     t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	t_screen_rect rect;

	if (maximum < 1)
		maximum = 1;
	if (value > maximum)
		value = maximum;
	rect = bar->get_rect() + m_status_offset;

	int width = value * rect.width() / maximum;

	rect.right = rect.left + width;
	rect = intersection(rect, source);
	if (rect.width() > 0 && rect.height() > 0)
		bar->draw_to(rect - m_status_offset, bitmap, position + rect.top_left() + m_offset, get_alpha());
}

VA(0x00601260, 0x42f)
void t_combat_label::draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                             t_screen_point const& position) const
{
	t_screen_rect         text_rect;
	t_bitmap_layer const& layer = (*m_bitmaps)[m_layer];
	t_hero const*         hero = m_creature->get_hero();

	t_screen_rect rect = source - m_offset;

	layer.draw_to(rect, bitmap, position + source.top_left(), get_alpha());
	if (hero == NULL)
	{
		std::string text = abbreviate_number(m_creature->get_number(), *m_font, m_text_rect.width());
		int         width = m_font->get_width(text.c_str());

		text_rect = m_text_rect + position + m_offset;
		text_rect.left += (text_rect.width() - width) / 2;
		m_font->draw_to(bitmap, text_rect, text.c_str(), m_text_color, true, 0);
	}
	else
	{
		int            maximum_hit_points = m_creature->get_hit_points();
		int            hit_points = m_creature->get_hit_points() - m_creature->get_wounds();
		int            maximum_spell_points = m_creature->get_maximum_spell_points();
		int            spell_points = m_creature->get_spell_points();
		t_screen_point offset = m_offset + m_status_offset;

		if (spell_points > maximum_spell_points)
			spell_points = maximum_spell_points;
		m_background->draw_to(source - offset, bitmap, position + source.top_left(), get_alpha());
		draw_status_bar(hit_points, maximum_hit_points, m_health_bar, rect, bitmap, position);
		draw_status_bar(spell_points, maximum_spell_points, m_mana_bar, rect, bitmap, position);
	}
}

VA(0x00601690, 0x37)
void t_combat_label::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& position) const
{
	t_screen_rect rect = get_rect(time);

	draw_to(time, rect, bitmap, position);
}

int t_combat_label::get_footprint_size() const
{
	return 0;
}

int t_combat_label::get_height() const
{
	return 0;
}

VA(0x006016d0, 0x10f)
t_screen_rect t_combat_label::get_rect() const
{
	t_screen_rect result;

	result = (*m_bitmaps)[m_frames[m_is_selected][0]].get_rect();
	for (int i = 1; i < m_frames[m_is_selected].size(); i++)
		result = get_extent(result, (*m_bitmaps)[m_frames[m_is_selected][i]].get_rect());
	return result + m_offset;
}

VA(0x006017e0, 0x52)
t_screen_rect t_combat_label::get_rect(unsigned long time) const
{
	return (*m_bitmaps)[m_layer].get_rect() + m_offset;
}

t_screen_rect t_combat_label::get_shadow_rect() const
{
	return t_screen_rect(0, 0, 0, 0);
}

t_screen_rect t_combat_label::get_shadow_rect(unsigned long time) const
{
	return t_screen_rect(0, 0, 0, 0);
}

bool t_combat_label::hit_test(unsigned long time, t_screen_point const& point) const
{
	return false;
}

bool t_combat_label::is_underlay() const
{
	return false;
}

bool t_combat_label::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

VA(0x00601840, 0x94)
t_map_point_3d t_combat_label::compute_position(bool avoids_others) const
{
	t_map_point_3d       result = m_creature->get_footprint_center();
	t_battlefield const& battlefield = m_creature->get_battlefield();

	result.height += m_creature->get_height() + k_label_height;
	if (avoids_others)
		result = battlefield.compute_label_position(this, result);
	return result;
}

VA(0x006018e0, 0xb)
int t_combat_label::get_depth() const
{
	return t_abstract_combat_object::get_depth() - k_label_depth;
}

VA(0x006018f0, 0x14)
void t_combat_label::on_placed()
{
	if (m_creature == NULL)
		return;

	t_battlefield& battlefield = m_creature->get_battlefield();

	battlefield.add_creature_label(this);
}

VA(0x00601910, 0x14)
void t_combat_label::on_removed()
{
	if (m_creature == NULL)
		return;

	t_battlefield& battlefield = m_creature->get_battlefield();

	battlefield.remove_creature_label(this);
}

t_combat_object_type t_combat_label::get_object_type() const
{
	return k_combat_object_label;
}

VA(0x00601930, 0xf6)
bool t_combat_label::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	int             version = get<unsigned short>(stream);
	t_battlefield&  battlefield = reader.get_battlefield();

	if (version < 0 || version > 0)
		return false;
	if (!read_data(stream, reader.get_version()))
		return false;
	m_creature = reader.read_creature();

	t_player_color color = battlefield.get_player_color(m_creature->belongs_to_defender());

	set_creature(m_creature, color, battlefield.get_model_scale());
	m_is_selected = get<unsigned char>(stream) != 0;
	return true;
}

VA(0x00601a30, 0xa2)
bool t_combat_label::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<unsigned short>(stream, 0);
	if (!write_data(stream))
		return false;
	writer.write(m_creature);
	put<unsigned char>(stream, m_is_selected);
	return true;
}

void t_combat_label::place_during_read(t_battlefield& battlefield)
{
}
