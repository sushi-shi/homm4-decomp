#include "precompiled.h"

#include "battlefield_window.h"
#include "bitmap_cursor.h"
#include "bitmap_group_cache.h"
#include "can_cast.h"
#include "combat_path_finder.h"
#include "combat_spell_registration.h"
#include "combat_spell_single_target.h"
#include "combat_target.h"
#include "external_string.h"
#include "owned_ptr.h"

// Brings a creature to another place. The player chooses the creature first and then the place.
class t_teleport_spell : public t_combat_spell_single_target
{
public:
	t_teleport_spell(t_battlefield& battlefield, t_spell spell);

	virtual double          ai_weight(t_combat_creature const& target) const;
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual void            cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	void move_creature();

	t_map_point_2d                    m_destination;
	bool                              m_is_choosing_target;
	t_owned_ptr<t_combat_path_finder> m_path_finder; // of the target
	t_bitmap_cursor                   m_cursor;
}; // SIZE(t_teleport_spell, 0x54)

DATA_AT(0x00acefd0)
static t_combat_spell_registration<t_teleport_spell> const k_teleport_registration(k_spell_teleport);

DATA_AT(0x00acefc8)
static t_bitmap_group_cache const k_teleport_cursor("cursor.combat.teleport");

t_teleport_spell::t_teleport_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
	m_is_choosing_target = true;
	m_cursor.create(k_teleport_cursor.get());
}

VA(0x0087e840, 0x1b2)
void t_teleport_spell::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	if (m_battlefield.check_resistance(*m_battlefield.get_acting_creature(), *target, m_spell))
	{
		t_handler               handler;
		t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

		m_battlefield.set_spell(this);
		play_sound();
		handler = bound_handler(*this, &t_teleport_spell::move_creature);
		target->fade_out(handler, message);
	}
}

double t_teleport_spell::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_teleport_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

t_combat_spell::t_action_list t_teleport_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

DATA_AT(0x00acefb0)
static t_external_string const k_text_cannot_fit("cannot_fit.spells");

DATA_AT(0x00acef98)
static t_external_string const k_text_teleport("teleport.spells");

DATA_AT(0x00acef80)
static t_external_string const k_text_set_destination("set_destination.spells");

VA(0x0087ed30, 0x1ba)
t_mouse_window* t_teleport_spell::mouse_move(t_screen_point const& point, std::string& help_text)
{
	if (m_is_choosing_target)
		return t_combat_spell_single_target::mouse_move(point, help_text);

	t_map_point_2d cell;

	if (!m_battlefield.cell_hit_test(point, cell))
		return m_battlefield.get_blocked_cursor();
	if (!m_path_finder->get_data(cell).can_land)
	{
		help_text = replace_spell_keywords(k_text_cannot_fit, *m_caster, m_spell, m_target);
		return m_battlefield.get_blocked_cursor();
	}
	help_text = replace_spell_keywords(k_text_teleport, *m_caster, m_spell, m_target);
	return m_cursor.window;
}

VA(0x0087eef0, 0x1de)
bool t_teleport_spell::left_click(t_screen_point const& point)
{
	if (m_is_choosing_target)
	{
		t_combat_creature* creature = m_battlefield.creature_hit_test(point);

		if (creature == NULL)
			return false;
		if (!can_cast_on(creature, NULL))
			return false;
		m_target = creature;
		m_path_finder.reset(new t_combat_path_finder(*creature, false));
		m_path_finder->set_teleporting(true);
		m_is_choosing_target = false;
		m_battlefield.add_prompt(*m_target, k_text_set_destination);
		m_battlefield.get_window()->update_cursor();
		return true;
	}

	t_map_point_2d cell;

	if (!m_battlefield.cell_hit_test(point, cell))
		return false;
	if (!m_path_finder->get_data(cell).can_land)
		return false;
	m_destination = m_path_finder->get_data(cell).landing_point;
	m_battlefield.begin_spell(m_target);
	return true;
}

VA(0x0087f0d0, 0xbe)
void t_teleport_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator iterator = targets.begin();

	m_target = iterator->get_creature();
	++iterator;
	m_destination = *iterator->get_position();
	m_battlefield.begin_spell(m_target);
}

VA(0x0087f190, 0x16f)
void t_teleport_spell::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	targets.push_back(t_combat_target(m_destination));
	net_send_spell(targets);
}

VA(0x0087f300, 0x16b)
void t_teleport_spell::move_creature()
{
	t_battlefield&          battlefield = m_battlefield;
	t_combat_action_message message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	m_target->clear_influence();
	if (m_target->is_in_tower())
		m_target->remove_from_tower();
	battlefield.move_object(*m_target, m_destination << k_subcell_shift);
	if (battlefield.get_tower(m_destination, m_target->get_footprint()) != NULL)
		m_target->place_in_tower();
	m_target->set_influence();
	m_target->fade_in(message);
	battlefield.set_spell(NULL);
}
