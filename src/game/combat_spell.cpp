#include "precompiled.h"
#include "combat_spell.h"

#include <assert.h>
#include "debug_message.h"

#include "artifact.h"
#include "artifact_props.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_sounds.h"
#include "combat_target.h"
#include "combat_window.h"
#include "external_string.h"
#include "format_string.h"
#include "function_handler.h"
#include "handler.h"
// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
extern int q_1_name, q_2_name, q_3_name;
#include "network_manager.h"
#include "network_message.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

typedef t_artifact_prop::t_effect<t_artifact_prop::t_spell_charges_base, k_artifact_effect_spell_charges> t_spell_charges;

namespace
{
	DATA_AT(0x00aae378)
	t_external_string const k_combat_action_cast_spell("combat_action.cast_spell");
	DATA_AT(0x00aae360)
	t_external_string const k_combat_action_mirror_spell("combat_action.mirror_spell");
	DATA_AT(0x00aae348)
	t_external_string const k_combat_action_use_artifact("combat_action.use_artifact");
	DATA_AT(0x00aae330)
	t_external_string const k_combat_action_mirror_artifact("combat_action.mirror_artifact");
}

VA(0x00611bf0, 0xac)
t_combat_spell::t_combat_spell(t_battlefield& battlefield, t_spell spell) : m_battlefield(battlefield)
{
	m_is_from_artifact = false;
	m_artifact_slot = k_artifact_slot_none;
	m_backpack_index = -1;
	m_spell = spell;
	m_cast_spell = spell;
	m_caster = battlefield.get_acting_creature();
	m_artifact_type = k_artifact_none;
}

VA(0x00611cc0, 0x26)
void t_combat_spell::ai_cast_spell()
{
	m_battlefield.set_spell(this);
	begin_casting();
}

double t_combat_spell::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

bool t_combat_spell::can_cast(t_screen_point const& point) const
{
	return false;
}

VA(0x00611cf0, 0x93)
void t_combat_spell::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	cast_on(m_caster, target, power, false);
}

VA(0x00611d90, 0x66)
bool t_combat_spell::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored)
{
	return false;
}

VA(0x00611e00, 0x33e)
std::string t_combat_spell::get_action_text(bool mirrored) const
{
	if (mirrored)
	{
		if (m_is_from_artifact)
			return replace_keywords(k_combat_action_mirror_artifact, "%artifact", m_artifact_name);
		return replace_keywords(k_combat_action_mirror_spell, "%spell", get_short_spell_name(m_cast_spell));
	}
	if (m_is_from_artifact)
		return replace_keywords(k_combat_action_use_artifact, "%artifact", m_artifact_name);
	return replace_keywords(k_combat_action_cast_spell, "%spell", get_short_spell_name(m_cast_spell));
}

void t_combat_spell::left_button_down(t_screen_point const& point)
{
}

VA(0x00612140, 0x1a)
void t_combat_spell::execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power)
{
}

VA(0x00612160, 0x1d)
bool t_combat_spell::can_cast_on(t_combat_creature* target, std::string* reason) const
{
	return ::can_cast(*m_caster, m_spell, *target, reason);
}

t_mouse_window* t_combat_spell::mouse_move(t_screen_point const& point, std::string& help_text)
{
	return 0;
}

bool t_combat_spell::left_click(t_screen_point const& point)
{
	return false;
}

DATA_AT(0x00aae318)
static t_external_string const k_combat_action_spell_shackle_effect("combat_action.spell_shackle_effect");

namespace
{
	// Gives half of what a spell costs to the creature that cast Magic Leech on its caster.
	class t_magic_leech_action : public t_handler_base
	{
	public:
		t_magic_leech_action(t_counted_ptr<t_combat_creature> caster, int power);

		virtual void operator()();

		void receive_power(t_counted_ptr<t_combat_creature> target, t_map_point_2d position, t_handler handler);

	protected:
		t_counted_ptr<t_combat_creature> m_caster;
		t_counted_ptr<t_combat_creature> m_client;
		int                              m_power;
	}; // SIZE(t_magic_leech_action, 0x18)
}

VA(0x00612600, 0x189)
static void execute_spell_shackle(t_counted_ptr<t_combat_creature> creature, int damage)
{
	if (creature->get_number() == 0)
		return;

	t_battlefield&          battlefield = creature->get_battlefield();
	t_combat_action_message message(*creature, k_combat_action_spell_shackle_effect, k_combat_action_message_priority_2);

	damage = creature->modify_spell_damage(creature.get(), damage, k_spell_spell_shackle);
	battlefield.start_animation(*creature, k_spell_spell_shackle, message);
	creature->add_damage(damage, 0, false, false, message);
	creature->check_flinch(message);
	creature->apply_damage(battlefield, true);
}

VA(0x00612290, 0x368)
void t_combat_spell::pay_cost()
{
	t_battlefield& battlefield = m_battlefield;

	battlefield.get_data_cache().clear_paths();
	if (!m_is_from_artifact)
	{
		int cost = m_caster->get_spell_cost(m_spell);

		if (m_caster->is_active(k_spell_magic_leech) && cost > 1)
			battlefield.add_action(new t_magic_leech_action(m_caster, cost / 2), false);
		if (m_caster->is_active(k_spell_spell_shackle))
		{
			t_handler action;

			action = add_argument(add_1st_argument(function_2_handler(execute_spell_shackle), m_caster), cost * 10);
			battlefield.add_action(action, false);
		}
		m_caster->change_spell_points(-cost);
		return;
	}
	if (m_artifact_slot == k_artifact_slot_none)
	{
		assert(m_backpack_index >= 0);
		m_caster->remove_backpack(m_backpack_index);
		return;
	}

	t_artifact const&             artifact = m_caster->get_artifact(m_artifact_slot);
	t_artifact_effect_list const& effects = artifact.get_effects();

	for (int i = effects.size() - 1; i >= 0; i--)
	{
		t_artifact_effect* effect = effects[i].get();

		if (effect->get_effect() != k_artifact_effect_spell_charges)
			continue;

		t_spell_charges* charges = dynamic_cast<t_spell_charges*>(effect);

		if (charges == 0)
			continue;

		t_spell spell = charges->get_spell();

		if (spell != m_spell)
			continue;
		charges->use_spell_points(get_spell_cost(m_spell));
		return;
	}
	assert(false);
}

VA(0x00612790, 0xd2)
void t_combat_spell::play_sound() const
{
	t_cached_ptr<t_sound> sound = get_combat_sound(m_spell);

	if (sound != 0)
		sound->play(get_sound_volume());
}

VA(0x00612870, 0xef)
void t_combat_spell::set_artifact(t_artifact_slot slot, int backpack_index)
{
	m_is_from_artifact = true;
	m_artifact_slot = slot;
	m_backpack_index = backpack_index;

	t_artifact const* artifact;

	if (m_artifact_slot != k_artifact_slot_none)
		artifact = &m_caster->get_artifact(m_artifact_slot);
	else
	{
		assert(m_backpack_index >= 0);
		artifact = &m_caster->get_backpack_slot(m_backpack_index);
	}
	m_artifact_name = artifact->get_name(false);
	m_artifact_type = artifact->get_icon();
}

VA(0x00612960, 0x275)
void t_combat_spell::net_send_spell(t_spell spell, t_combat_target_list const& targets)
{
	try
	{
		t_combat_window* window = m_battlefield.get_combat_window();

		if (!window->is_network_game() || m_battlefield.is_computer_controlled(*m_caster))
			return;

		t_counted_ptr<t_network_message> message = new t_network_message(k_message_cast_spell);

		put<unsigned short>(*message, spell);
		put(*message, m_is_from_artifact);
		if (m_is_from_artifact)
		{
			put<signed char>(*message, m_artifact_slot);
			put(*message, m_backpack_index);
		}
		put<unsigned short>(*message, targets.size());

		t_combat_target_list::const_iterator target;

		for (target = targets.begin(); target != targets.end(); ++target)
			target->write(*message);
		get_network_manager()->send(window->get_remote_opponent_player_id(), message);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x00612be0, 0x11)
void t_combat_spell::net_send_spell(t_combat_target_list const& targets)
{
	net_send_spell(m_spell, targets);
}

DATA_AT(0x00aae300)
static t_external_string const k_combat_action_mana_leech("combat_action.mana_leech_spell");

VA(0x00612d10, 0x101)
t_magic_leech_action::t_magic_leech_action(t_counted_ptr<t_combat_creature> caster, int power)
{
	m_caster = caster;
	m_client = caster->get_magic_leech_client();
	m_power = power;
}

VA(0x00612ef0, 0x215)
void t_magic_leech_action::operator()()
{
	if (m_client->get_number() == 0)
		return;

	t_battlefield&                                                battlefield = m_client->get_battlefield();
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_handler                                                     self = this;
	t_combat_action_message message(*m_client, k_combat_action_mana_leech, k_combat_action_message_priority_2);

	battlefield.start_animation(*m_caster, k_spell_magic_leech, message);
	handler = add_3rd_argument(bound_handler(*this, &t_magic_leech_action::receive_power), self);
	battlefield.launch_missile(k_missile_mana, *m_caster, m_caster->get_body_center(), m_client->get_body_center(), handler, message);
}

VA(0x00613110, 0xfd)
void t_magic_leech_action::receive_power(t_counted_ptr<t_combat_creature> target, t_map_point_2d position, t_handler handler)
{
	t_battlefield& battlefield = m_client->get_battlefield();

	m_client->change_spell_points(m_power);
	battlefield.add_text(*m_client, format_string("+%i", m_power), m_client->get_message_color(), k_message_icon_spell_points);
	battlefield.update_state();
}
