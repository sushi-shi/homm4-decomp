#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_basic_dialog;

#include "luck_object.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_stack.h"
#include "external_string.h"
#include "mana_source.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "stat_type.h"
#include "streambuf_operators.h"

static int const k_version = 1;

// The numbers of two of the six fountains.
static int const k_fountain_of_fortune_subtype = 4;
static int const k_fountain_of_youth_subtype = 5;

namespace
{
	// Makes the objects of a class that wants to know how much it gives.
	template <class t_object>
	class t_bonus_factory : public t_object_factory_base
	{
	public:
		t_bonus_factory(int bonus)
		{
			m_bonus = bonus;
		}

		virtual t_stationary_adventure_object* create(std::string const&                 model_name,
		                                              t_qualified_adv_object_type const& type) const
		{
			return new t_object(model_name, m_bonus);
		}

	private:
		int m_bonus;
	};

	template <class t_object>
	class t_register_object : public t_object_registration_base
	{
	public:
		t_register_object(int bonus, t_adv_object_type type);
		t_register_object(int bonus, t_adv_object_type type, int major_subtype);

	private:
		t_bonus_factory<t_object> m_factory;
	};

	template <class t_object>
	t_register_object<t_object>::t_register_object(int bonus, t_adv_object_type type)
		: t_object_registration_base(type, &m_factory), m_factory(bonus)
	{
	}

	template <class t_object>
	t_register_object<t_object>::t_register_object(int bonus, t_adv_object_type type, int major_subtype)
		: t_object_registration_base(type, major_subtype, &m_factory), m_factory(bonus)
	{
	}

	DATA_AT(0x00abdee0)
	t_register_object<t_luck_object> const k_oyster_registration(1, k_adv_object_oyster);
	DATA_AT(0x00abded8)
	t_register_object<t_luck_object> const k_clover_field_registration(1, k_adv_object_clover_field);
	DATA_AT(0x00abded0)
	t_register_object<t_luck_object> const k_dolphin_school_registration(2, k_adv_object_dolphin_school);
	DATA_AT(0x00abdec8)
	t_register_object<t_luck_object> const k_faerie_ring_registration(1, k_adv_object_faerie_ring);
	DATA_AT(0x00abdec0)
	t_register_object<t_luck_object> const k_fountain_of_fortune_registration(1, k_adv_object_fountain,
	                                                                          k_fountain_of_fortune_subtype);
	DATA_AT(0x00abdeb8)
	t_register_object<t_luck_object> const k_rainbow_registration(2, k_adv_object_rainbow);
	// Retail bug: the texts of the Buoy and of the Idol of Fortune promise luck and morale. The
	// Buoy gives morale alone, and the idol one of the two.
	DATA_AT(0x00abdeb0)
	t_register_object<t_morale_object> const k_buoy_registration(1, k_adv_object_buoy);
	DATA_AT(0x00abdea8)
	t_register_object<t_morale_object> const k_fountain_of_youth_registration(1, k_adv_object_fountain,
	                                                                          k_fountain_of_youth_subtype);
	DATA_AT(0x00abdea4)
	t_object_registration<t_adv_blattner_stone> const k_blattner_stone_registration(k_adv_object_blattner_stone);
	DATA_AT(0x00abdea0)
	t_object_registration<t_adv_idol_of_fortune> const k_idol_of_fortune_registration(k_adv_object_idol_of_fortune);
}

VA(0x0075d950, 0x1c5)
t_luck_object::t_luck_object(t_stationary_adventure_object const& object, int bonus)
	: t_stationary_adventure_object(object)
{
	m_bonus = bonus;
}

VA(0x0075dbb0, 0x1c)
void t_luck_object::add_bonus(t_creature_stack& creature)
{
	creature.add_bonus(k_stat_luck, m_bonus, get_type());
}

VA(0x0075dbd0, 0x10)
void t_luck_object::add_icons(t_basic_dialog* dialog)
{
	dialog->add_luck(m_bonus);
}

VA(0x0075dbe0, 0x409)
void t_luck_object::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	bool              has_effect = false;
	t_creature_array& creatures = army->get_creatures();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() == 0)
			continue;
		if (creatures[i].has_temporary_bonus(get_type()))
			continue;
		add_bonus(creatures[i]);
		has_effect = true;
	}
	if (army->get_owner()->is_computer())
		return;

	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(0);

	if (has_effect)
	{
		text = get_text("initial");
		add_icons(dialog);
	}
	else
		text = get_text("empty");
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_title(get_name());
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_luck)->play(get_sound_volume());
	dialog->run_modal();
	frame->update_army();
	play_music(music);
}

bool t_luck_object::visited(t_army const* army) const
{
	if (army == 0)
		return false;

	t_creature_array const& creatures = army->get_creatures();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() == 0)
			continue;
		if (!creatures[i].has_temporary_bonus(get_type()))
			return false;
	}
	return true;
}

VA(0x0075dff0, 0x1a)
float t_luck_object::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return ai_value_of_luck_change(army, get_type(), m_bonus);
}

VA(0x0075e010, 0x228)
std::string t_luck_object::get_balloon_help() const
{
	t_adventure_frame* frame = get_adventure_frame();
	t_army*            army = frame->get_selected_army();

	if (visited(army))
	{
		std::string result;

		result = get_name();
		result += "\n";
		result += k_text_no_benefit;
		return result;
	}
	return get_name();
}

int t_luck_object::get_version() const
{
	return k_version;
}

VA(0x0075e240, 0x62)
bool t_luck_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		m_bonus = 1;
	else
		m_bonus = get<unsigned char>(stream);
	return true;
}

VA(0x0075e2b0, 0x251)
void t_luck_object::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_army*     army = frame->get_selected_army();
	std::string text;

	if (visited(army))
		text = get_text("help.empty");
	else
		text = get_text("help");
	show_popup_text(text, event.screen_point);
}

VA(0x0075e510, 0x3f)
bool t_luck_object::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_bonus);
	return true;
}

VA(0x0075e550, 0x1c)
void t_morale_object::add_bonus(t_creature_stack& creature)
{
	creature.add_bonus(k_stat_morale, m_bonus, get_type());
}

VA(0x0075e570, 0x10)
void t_morale_object::add_icons(t_basic_dialog* dialog)
{
	dialog->add_morale(m_bonus);
}

VA(0x0075e580, 0x1a)
float t_morale_object::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return ai_value_of_morale_change(army, get_type(), m_bonus);
}

VA(0x0075e5a0, 0x35)
void t_adv_blattner_stone::add_bonus(t_creature_stack& creature)
{
	creature.add_bonus(k_stat_morale, m_bonus, get_type());
	creature.add_bonus(k_stat_luck, m_bonus, get_type());
}

VA(0x0075e5e0, 0x23)
void t_adv_blattner_stone::add_icons(t_basic_dialog* dialog)
{
	dialog->add_morale(m_bonus);
	dialog->add_luck(m_bonus);
}

VA(0x0075e610, 0x3d)
float t_adv_blattner_stone::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return ai_value_of_morale_change(army, get_type(), m_bonus) + ai_value_of_luck_change(army, get_type(), m_bonus);
}

VA(0x0075e650, 0x5a)
void t_adv_idol_of_fortune::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                             t_adventure_frame* frame)
{
	m_gives_luck = random(2) == 1;
	t_luck_object::activate_trigger(army, point, direction, frame);
}

VA(0x0075e6b0, 0x3c)
void t_adv_idol_of_fortune::add_bonus(t_creature_stack& creature)
{
	if (m_gives_luck)
		creature.add_bonus(k_stat_luck, m_bonus, get_type());
	else
		creature.add_bonus(k_stat_morale, m_bonus, get_type());
}

VA(0x0075e6f0, 0x27)
void t_adv_idol_of_fortune::add_icons(t_basic_dialog* dialog)
{
	if (m_gives_luck)
		dialog->add_luck(m_bonus);
	else
		dialog->add_morale(m_bonus);
}

VA(0x0075e720, 0x43)
float t_adv_idol_of_fortune::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return (ai_value_of_morale_change(army, get_type(), m_bonus) + ai_value_of_luck_change(army, get_type(), m_bonus)) * 0.5f;
}
