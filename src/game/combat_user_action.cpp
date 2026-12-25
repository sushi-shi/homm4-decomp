// What a click on the battlefield does: each action knows how it is carried out
// and which cursor shows it.
#include "precompiled.h"
#include "combat_user_action.h"

#include "attack_angle.h"
#include "attackable_object.h"
#include "battlefield.h"
#include "combat_creature.h"
#include "combat_path_finder.h"
#include "combat_spell.h"
#include "combat_target.h"
#include "combat_window.h"
#include "creature_ability.h"
#include "external_string.h"
#include "mouse_window.h"
#include "replace_keywords.h"
#include "va.h"

namespace
{
// A shot that hits all who stand near a cell.
class t_combat_user_action_area : public t_combat_user_action
{
public:
	t_combat_user_action_area(t_screen_point const& point, t_map_point_2d const& position, t_combat_creature* creature);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);

private:
	t_combat_creature* m_creature; // 0 if there is none
	t_map_point_2d     m_position;
}; // SIZE(t_combat_user_action_area, 0x1c)

class t_combat_user_action_melee : public t_combat_user_action
{
public:
	t_combat_user_action_melee(t_screen_point const& point, t_attack_angle const& angle, t_abstract_combat_object* object);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);

private:
	t_attack_angle            m_angle;
	t_attackable_object*      m_target;
	t_abstract_combat_object* m_object;
}; // SIZE(t_combat_user_action_melee, 0x2c)

class t_combat_user_action_move : public t_combat_user_action
{
public:
	t_combat_user_action_move(t_screen_point const& point, t_map_point_2d const& position);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);

private:
	t_map_point_2d m_position;
}; // SIZE(t_combat_user_action_move, 0x18)

// Nothing, but the help tells what is known about the creature.
class t_combat_user_action_none : public t_combat_user_action
{
public:
	t_combat_user_action_none(t_battlefield& battlefield, t_screen_point const& point, t_combat_creature* creature);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);

private:
	std::string        m_help_text;
	t_combat_creature* m_creature;
}; // SIZE(t_combat_user_action_none, 0x24)

class t_combat_user_action_ranged : public t_combat_user_action
{
public:
	t_combat_user_action_ranged(t_screen_point const& point, t_combat_creature* target);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);

private:
	t_combat_creature* m_target;
}; // SIZE(t_combat_user_action_ranged, 0x14)

class t_combat_user_action_spell : public t_combat_user_action
{
public:
	t_combat_user_action_spell(t_screen_point const& point);

	virtual void                 execute(t_battlefield& battlefield) const;
	virtual t_combat_cursor_mode get_action() const;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text);
}; // SIZE(t_combat_user_action_spell, 0x10)
}

t_combat_user_action::~t_combat_user_action()
{
}

t_combat_user_action_area::t_combat_user_action_area(t_screen_point const& point, t_map_point_2d const& position,
                                                     t_combat_creature* creature)
	: t_combat_user_action(point)
{
	m_position = position;
	m_creature = creature;
}

VA(0x006260c0, 0x86)
void t_combat_user_action_area::execute(t_battlefield& battlefield) const
{
	t_combat_window* window = battlefield.get_combat_window();

	window->net_send_begin_ranged_attack(m_position);
	battlefield.begin_ranged_attack(m_position);
}

t_combat_cursor_mode t_combat_user_action_area::get_action() const
{
	return k_combat_cursor_mode_ranged;
}

VA(0x00626150, 0x55)
t_mouse_window* t_combat_user_action_area::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	t_combat_creature* creature = battlefield.get_acting_creature();
	int                distance = creature->get_edge_distance(m_position);
	int                factor = creature->get_range_effect(distance, false);

	battlefield.select_targets(m_position, *creature);
	return battlefield.get_ranged_cursor(m_creature, factor, help_text);
}

t_combat_user_action_melee::t_combat_user_action_melee(t_screen_point const& point, t_attack_angle const& angle,
                                                       t_abstract_combat_object* object)
	: t_combat_user_action(point)
{
	m_angle = angle;
	m_object = object;
	m_target = object->get_attackable_object();
}

VA(0x006261b0, 0xb6)
void t_combat_user_action_melee::execute(t_battlefield& battlefield) const
{
	t_combat_window* window = battlefield.get_combat_window();
	bool             returns = battlefield.get_acting_creature()->has_ability(k_ability_strike_and_return)
	               && battlefield.get_preferred_action() != k_combat_cursor_mode_melee;

	window->net_send_move_to_attack(m_object, m_angle.position, returns);
	battlefield.move_to_attack(m_object, m_angle.position, returns);
}

t_combat_cursor_mode t_combat_user_action_melee::get_action() const
{
	return k_combat_cursor_mode_melee;
}

VA(0x00626270, 0xbc)
t_mouse_window* t_combat_user_action_melee::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	t_combat_creature* creature = battlefield.get_acting_creature();

	if (creature->has_ability(k_ability_breath_attack))
		battlefield.show_breath_targets(*creature, *m_target, m_screen_point);
	else if (creature->has_ability(k_ability_arc_breath_attack))
		battlefield.show_multi_attack_targets(*creature, *m_target, m_screen_point, true);
	else if (creature->has_ability(k_ability_3_headed_attack) || creature->has_ability(k_ability_hydra_strike))
		battlefield.show_multi_attack_targets(*creature, *m_target, m_screen_point, false);
	else
		battlefield.select_target(dynamic_cast<t_combat_creature*>(m_object));
	return battlefield.get_melee_cursor(m_screen_point, m_target, help_text);
}

t_combat_user_action_move::t_combat_user_action_move(t_screen_point const& point, t_map_point_2d const& position)
	: t_combat_user_action(point)
{
	m_position = position;
}

VA(0x00626330, 0x27)
void t_combat_user_action_move::execute(t_battlefield& battlefield) const
{
	t_combat_window* window = battlefield.get_combat_window();

	window->net_send_begin_move(m_position);
	battlefield.begin_move(m_position);
}

t_combat_cursor_mode t_combat_user_action_move::get_action() const
{
	return k_combat_cursor_mode_move;
}

VA(0x00626360, 0x26)
t_mouse_window* t_combat_user_action_move::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	battlefield.select_target(0);
	return battlefield.get_move_cursor(m_position, help_text);
}

static t_external_string const k_text_is_cowardly("is_cowardly.combat");
static t_external_string const k_text_are_cowardly("are_cowardly.combat");
static t_external_string const k_text_is_peaceful("is_peaceful.combat");
static t_external_string const k_text_are_peaceful("are_peaceful.combat");

VA(0x006267d0, 0x469)
t_combat_user_action_none::t_combat_user_action_none(t_battlefield& battlefield, t_screen_point const& point,
                                                     t_combat_creature* creature)
	: t_combat_user_action(point)
{
	t_combat_creature* acting_creature = battlefield.get_acting_creature();

	m_creature = creature;
	battlefield.select_target(creature);
	if (creature == 0)
		return;
	m_help_text = creature->get_name(false);
	if (!acting_creature->is_friendly(*creature))
	{
		if (acting_creature->is_active(k_spell_song_of_peace))
		{
			if (acting_creature->get_number() == 1)
				m_help_text = k_text_is_peaceful;
			else
				m_help_text = k_text_are_peaceful;
		}
		if (acting_creature->check_cowardice(*creature))
		{
			if (acting_creature->get_number() == 1)
				m_help_text = k_text_is_cowardly;
			else
				m_help_text = k_text_are_cowardly;
		}
		m_help_text = replace_keywords(m_help_text, "%the_creature", acting_creature->get_name(true), "%the_creatures",
		                               acting_creature->get_name(true));
		m_help_text = replace_keywords(m_help_text, "%the_enemy", creature->get_name(true));
	}
}

void t_combat_user_action_none::execute(t_battlefield& battlefield) const
{
}

t_combat_cursor_mode t_combat_user_action_none::get_action() const
{
	return k_combat_cursor_mode_none;
}

VA(0x00626cb0, 0x14e)
t_mouse_window* t_combat_user_action_none::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	help_text = m_help_text;
	if (m_creature != 0)
		return battlefield.get_info_cursor();
	return battlefield.get_normal_cursor();
}

t_combat_user_action_ranged::t_combat_user_action_ranged(t_screen_point const& point, t_combat_creature* target)
	: t_combat_user_action(point)
{
	m_target = target;
}

VA(0x00626e00, 0x7b)
void t_combat_user_action_ranged::execute(t_battlefield& battlefield) const
{
	t_combat_window* window = battlefield.get_combat_window();

	window->net_send_begin_ranged_attack(m_target);
	battlefield.begin_ranged_attack(m_target);
}

t_combat_cursor_mode t_combat_user_action_ranged::get_action() const
{
	return k_combat_cursor_mode_ranged;
}

VA(0x00626e80, 0x40)
t_mouse_window* t_combat_user_action_ranged::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	t_combat_creature* creature = battlefield.get_acting_creature();
	int                factor = battlefield.get_range_factor(*creature, *m_target);

	battlefield.select_target(m_target);
	return battlefield.get_ranged_cursor(m_target, factor, help_text);
}

t_combat_user_action_spell::t_combat_user_action_spell(t_screen_point const& point)
	: t_combat_user_action(point)
{
}

VA(0x00626ec0, 0x10)
void t_combat_user_action_spell::execute(t_battlefield& battlefield) const
{
	battlefield.cast_default_spell(m_screen_point);
}

t_combat_cursor_mode t_combat_user_action_spell::get_action() const
{
	return k_combat_cursor_mode_spell;
}

VA(0x00626ed0, 0x20)
t_mouse_window* t_combat_user_action_spell::get_cursor(t_battlefield& battlefield, std::string& help_text)
{
	return battlefield.get_default_spell()->mouse_move(m_screen_point, help_text);
}

VA(0x00626ef0, 0xb9)
t_counted_ptr<t_combat_user_action> compare_user_actions(t_combat_user_action* old_action, t_combat_user_action* new_action)
{
	if (old_action == 0)
		return new_action;
	if (old_action->get_action() == new_action->get_action())
		return new_action;
	if (old_action->get_action() == k_combat_cursor_mode_none)
		return new_action;
	if (old_action->get_action() == k_combat_cursor_mode_move)
		return new_action;

	t_screen_point distance;

	distance = old_action->get_screen_point() - new_action->get_screen_point();
	int square = distance.x * distance.x + distance.y * distance.y;

	if (square >= 25)
		return new_action;
	return old_action;
}

static t_counted_ptr<t_combat_user_action> create_melee_action(t_battlefield& battlefield, t_screen_point const& point,
                                                               t_combat_creature* target);
static t_counted_ptr<t_combat_user_action> create_move_action(t_battlefield& battlefield, t_screen_point const& point);
static t_counted_ptr<t_combat_user_action> create_ranged_action(t_battlefield& battlefield, t_screen_point const& point,
                                                                t_combat_creature* target);
static t_counted_ptr<t_combat_user_action> create_spell_action(t_battlefield& battlefield, t_screen_point const& point);

VA(0x00626fb0, 0x39c)
t_counted_ptr<t_combat_user_action> get_combat_user_action(t_battlefield& battlefield, t_screen_point const& point,
                                                           t_combat_creature* target)
{
	t_combat_cursor_mode                mode = battlefield.get_preferred_action();
	t_counted_ptr<t_combat_user_action> result;

	switch (mode)
	{
	case k_combat_cursor_mode_strike_and_return:
	case k_combat_cursor_mode_melee:
		result = create_melee_action(battlefield, point, target);
		break;
	case k_combat_cursor_mode_move:
		result = create_move_action(battlefield, point);
		break;
	case k_combat_cursor_mode_ranged:
		result = create_ranged_action(battlefield, point, target);
		break;
	case k_combat_cursor_mode_spell:
		result = create_spell_action(battlefield, point);
		break;
	}
	if (result != 0)
		return result;
	result = create_ranged_action(battlefield, point, target);
	if (result != 0)
		return result;
	result = create_melee_action(battlefield, point, target);
	if (result != 0)
		return result;
	result = create_spell_action(battlefield, point);
	if (result != 0)
		return result;
	result = create_move_action(battlefield, point);
	if (result != 0)
		return result;
	return new t_combat_user_action_none(battlefield, point, target);
}

VA(0x00627350, 0x270)
static t_counted_ptr<t_combat_user_action> create_melee_action(t_battlefield& battlefield, t_screen_point const& point,
                                                               t_combat_creature* target)
{
	t_combat_creature* creature = battlefield.get_acting_creature();
	t_attack_angle     angle;

	if (target != 0)
	{
		if (!creature->check_cowardice(*target) && !creature->is_active(k_spell_song_of_peace) && !creature->is_friendly(*target)
		    && battlefield.get_attack_angle(point, target, angle))
			return new t_combat_user_action_melee(point, angle, target);
	}
	else
	{
		t_abstract_combat_object* object = battlefield.attackable_hit_test(point);

		if (object == 0)
			return 0;

		t_attackable_object* attackable_object = object->get_attackable_object();

		if (creature->is_friendly(*attackable_object))
			return 0;
		if (!battlefield.get_attack_angle(point, attackable_object, angle))
			return 0;
		return new t_combat_user_action_melee(point, angle, object);
	}
	return 0;
}

VA(0x006275c0, 0x131)
static t_counted_ptr<t_combat_user_action> create_move_action(t_battlefield& battlefield, t_screen_point const& point)
{
	t_map_point_2d position;

	if (!battlefield.cell_hit_test(point, position))
		return 0;

	t_combat_creature*        creature = battlefield.get_acting_creature();
	t_combat_path_finder&     path_finder = creature->get_path_finder(false);
	t_combat_path_data const* data = &path_finder.get_data(position);

	if (!data->can_land)
		return 0;
	position = data->landing_point;
	data = &path_finder.get_data(position);
	if (data->cost == 0)
		return 0;
	return new t_combat_user_action_move(point, position);
}

VA(0x00627700, 0x192)
static t_counted_ptr<t_combat_user_action> create_ranged_action(t_battlefield& battlefield, t_screen_point const& point,
                                                                t_combat_creature* target)
{
	t_combat_creature* creature = battlefield.get_acting_creature();

	if (!battlefield.can_shoot(*creature))
		return 0;
	if (creature->is_active(k_spell_song_of_peace))
		return 0;
	if (creature->has_area_effect_attack())
	{
		t_map_point_2d position;

		if (!battlefield.cell_hit_test(point, position))
			return 0;

		int factor = battlefield.get_area_range_factor(target, position, get_area_attack_radius(*creature));

		if (factor == 0)
			return 0;
		return new t_combat_user_action_area(point, position, target);
	}
	if (target == 0)
		return 0;
	if (creature->check_cowardice(*target) || creature->is_friendly(*target))
		return 0;

	int factor = battlefield.get_range_factor(*creature, *target);

	if (factor > 0)
		return new t_combat_user_action_ranged(point, target);
	return 0;
}

VA(0x006278a0, 0x7f)
static t_counted_ptr<t_combat_user_action> create_spell_action(t_battlefield& battlefield, t_screen_point const& point)
{
	t_combat_spell* spell = battlefield.get_default_spell();

	if (spell == 0)
		return 0;
	if (!spell->can_cast(point))
		return 0;
	return new t_combat_user_action_spell(point);
}
