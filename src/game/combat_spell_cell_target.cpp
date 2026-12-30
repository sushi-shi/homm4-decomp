#include "precompiled.h"
#include "combat_spell_cell_target.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_object_model_cache.h"
#include "combat_target.h"
#include "external_string.h"
#include "format_string.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "stationary_combat_object.h"

extern t_external_string const k_text_cast_spell; // stands in can_cast

VA(0x00613900, 0x2b)
t_combat_spell_cell_target::t_combat_spell_cell_target(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
{
}

VA(0x00613950, 0xd0)
t_combat_spell_cell_target::~t_combat_spell_cell_target()
{
	if (m_target_shadow.get() != NULL && m_target_shadow->get_list_position() != NULL)
		m_battlefield.remove_object(m_target_shadow);
}

VA(0x00613a20, 0x1ba)
bool t_combat_spell_cell_target::begin_casting()
{
	t_combat_object_model_cache model;
	std::string                 name;

	int size = get_footprint_size();

	name = format_string("target_shadow.%i", size);
	model = get_combat_object_model_cache(name, m_battlefield.get_model_scale());
	m_target_shadow = new t_stationary_combat_object(m_battlefield, model, false);
	return true;
}

VA(0x00613be0, 0x36)
void t_combat_spell_cell_target::begin_remote_casting(t_combat_target_list const& targets)
{
	m_target_cell = *targets.front().get_position();
	m_battlefield.begin_spell(m_target_cell);
}

VA(0x00613c20, 0x10b)
void t_combat_spell_cell_target::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(m_target_cell);
	net_send_spell(targets);
}

VA(0x00613d30, 0x6a)
bool t_combat_spell_cell_target::can_cast(t_screen_point const& point) const
{
	t_map_point_2d cell;

	if (!m_battlefield.cell_hit_test(point, cell))
		return false;
	if (!check_line_of_sight(*m_caster, m_spell, cell, NULL))
		return false;
	return can_cast_here(cell, NULL);
}

VA(0x00613da0, 0x2cc)
t_mouse_window* t_combat_spell_cell_target::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_map_point_2d cell;

	m_battlefield.select_target(NULL);
	if (!m_battlefield.cell_hit_test(point, cell) || !check_line_of_sight(*m_caster, m_spell, cell, &help_text)
	    || !can_cast_here(cell, &help_text))
	{
		m_battlefield.remove_object(m_target_shadow);
		return m_battlefield.get_blocked_cursor();
	}

	int            size = get_footprint_size();
	int            offset = (size - 1) / 2;
	t_map_point_2d corner = cell - t_map_point_2d(offset, offset);

	if (m_target_shadow->get_list_position() == NULL)
		m_battlefield.place_object(m_target_shadow, corner << k_subcell_shift);
	else if (corner != m_target_shadow->get_cell_position())
		m_battlefield.move_object(*m_target_shadow, corner << k_subcell_shift);
	help_text = replace_keywords(k_text_cast_spell, "%spell_name", get_spell_name(m_spell));
	return m_battlefield.get_spell_cursor();
}

VA(0x00614070, 0xa1)
bool t_combat_spell_cell_target::left_click(t_screen_point const& point)
{
	t_map_point_2d cell;

	if (!m_battlefield.cell_hit_test(point, cell) || !check_line_of_sight(*m_caster, m_spell, cell, NULL) || !can_cast_here(cell, NULL))
		return false;
	m_target_cell = cell;
	m_battlefield.remove_object(m_target_shadow);
	m_battlefield.begin_spell(cell);
	return true;
}
