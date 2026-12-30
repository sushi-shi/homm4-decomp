#include "precompiled.h"

#include "martyr.h"

#include "abstract_combat_ai_action.h"
#include "battlefield_window.h"
#include "bitmap_cursor.h"
#include "bitmap_group_cache.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_spell_registration.h"
#include "combat_spell_single_target.h"
#include "combat_target.h"
#include "external_string.h"
#include "replace_keywords.h"

// A creature of the player takes the damage for another one. The player chooses the martyr first.
class t_spell_martyr : public t_combat_spell_single_target
{
public:
	t_spell_martyr(t_battlefield& battlefield, t_spell spell);

	virtual double          ai_weight(t_combat_creature const& target) const;
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual bool            cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                                bool mirrored);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual t_mouse_window* get_spell_cursor() const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	t_counted_ptr<t_combat_creature> m_client; // the one that is protected
	t_bitmap_cursor                  m_client_cursor;
	t_bitmap_cursor                  m_martyr_cursor;
	bool                             m_is_choosing_martyr;
}; // SIZE(t_spell_martyr, 0x54)

static t_combat_spell_registration<t_spell_martyr> const k_registration(k_spell_martyr);

DATA_AT(0x00abe6d8)
static t_bitmap_group_cache const k_martyr_cursor("cursor.combat.martyr");

DATA_AT(0x00abe6d0)
static t_bitmap_group_cache const k_client_cursor("cursor.combat.martyr_client");

VA(0x0078b300, 0x11e)
t_spell_martyr::t_spell_martyr(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
	m_is_choosing_martyr = true;
	m_martyr_cursor.create(k_martyr_cursor.get());
	m_client_cursor.create(k_client_cursor.get());
}

// The computer never casts it: no target is worth anything, and it makes no plan for the spell.
double t_spell_martyr::ai_weight(t_combat_creature const&) const
{
	return 0.0;
}

double t_spell_martyr::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

VA(0x0078b620, 0x151)
bool t_spell_martyr::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature>, int, bool mirrored)
{
	t_combat_action_message message(*caster, get_action_text(mirrored), k_combat_action_message_priority_normal);

	m_battlefield.start_animation(*m_client, k_spell_martyr_client, message);
	m_battlefield.start_animation(*m_target, k_spell_martyr, message);
	m_client->set_spell(k_spell_martyr, message, 0, k_spell_source_cast);
	m_client->set_martyr_protector(m_target);
	return true;
}

t_combat_spell::t_action_list t_spell_martyr::generate_combat_ai_action_list(t_combat_ai&)
{
	return t_action_list();
}

VA(0x0078b780, 0xf)
t_mouse_window* t_spell_martyr::get_spell_cursor() const
{
	if (m_is_choosing_martyr)
		return m_martyr_cursor.window;
	return m_client_cursor.window;
}

DATA_AT(0x00abe6b8)
static t_external_string const k_text_same_creature("same_creature.spells");

DATA_AT(0x00abe6a0)
static t_external_string const k_text_protect_creatures("protect_creatures.spells");

VA(0x0078b9b0, 0x3aa)
t_mouse_window* t_spell_martyr::mouse_move(t_screen_point const& point, std::string& help_text)
{
	if (m_is_choosing_martyr)
		return t_combat_spell_single_target::mouse_move(point, help_text);

	t_combat_creature* creature = m_battlefield.creature_hit_test(point);
	t_mouse_window*    cursor;

	m_battlefield.select_target(creature);
	cursor = m_battlefield.get_blocked_cursor();
	if (creature == NULL)
		return cursor;
	cursor = m_battlefield.get_spell_cannot_cast_cursor();
	if (!::can_cast(*m_caster, m_spell, *creature, &help_text))
		return cursor;
	if (creature == m_target)
	{
		help_text = replace_keywords(k_text_same_creature, "%the_creatures", m_target->get_name(true));
		return cursor;
	}
	help_text = replace_keywords(k_text_protect_creatures, "%the_client", creature->get_name(true), "%the_creatures",
	                             m_target->get_name(true));
	return m_client_cursor.window;
}

DATA_AT(0x00abe688)
static t_external_string const k_text_choose_client("choose_client.spells");

VA(0x0078be70, 0xda)
bool t_spell_martyr::left_click(t_screen_point const& point)
{
	t_combat_creature* creature = m_battlefield.creature_hit_test(point);

	if (creature == NULL)
		return false;
	if (!::can_cast(*m_caster, m_spell, *creature, NULL))
		return false;
	if (m_is_choosing_martyr)
	{
		m_target = creature;
		m_battlefield.add_prompt(*creature, k_text_choose_client);
		m_is_choosing_martyr = false;
		m_battlefield.get_window()->update_cursor();
		return true;
	}
	if (creature == m_target)
		return false;
	m_client = creature;
	m_battlefield.begin_spell(m_target);
	return true;
}

VA(0x0078bf50, 0xf4)
void t_spell_martyr::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator target = targets.begin();

	m_target = target->get_creature();
	target++;
	m_client = target->get_creature();
	m_battlefield.begin_spell(m_target);
}

VA(0x0078c050, 0x186)
void t_spell_martyr::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(t_combat_target(m_target));
	targets.push_back(t_combat_target(m_client));
	net_send_spell(targets);
}

VA(0x0078c1e0, 0xec)
t_martyr_action::t_martyr_action(t_counted_ptr<t_combat_creature> client, t_counted_ptr<t_combat_creature> martyr, int damage,
                                 bool is_permanent)
{
	m_client = client;
	m_martyr = martyr;
	m_damage = damage;
	m_is_permanent = is_permanent;
}

DATA_AT(0x00abe670)
static t_external_string const k_combat_action_martyr_protector_effect("combat_action.martyr_protector_effect");

VA(0x0078c490, 0x127)
void t_martyr_action::operator()()
{
	if (m_martyr->get_number() > 0)
	{
		t_battlefield&          battlefield = m_martyr->get_battlefield();
		t_combat_action_message message(*m_martyr, k_combat_action_martyr_protector_effect, k_combat_action_message_priority_normal);

		battlefield.start_animation(*m_martyr, k_spell_martyr, message);
		m_martyr->add_damage(m_damage, NULL, false, m_is_permanent, message);
		m_martyr->check_flinch(message);
		m_martyr->apply_damage(battlefield, true);
	}
}
