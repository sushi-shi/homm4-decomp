#include "precompiled.h"

#include "adv_windmill.h"

#include "adventure_ai.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_map_version = 2;
	int const k_version = 1;
	// Evidence: adventure_map.h has it too, but the executable has only the two initializers that
	// this file has without that header.
	int const k_days_in_week = 7;

	DATA(0x00a97f90)
	t_object_registration<t_adv_windmill> const k_registration(k_adv_object_windmill);

	inline int to_base_save_format_version(int version)
	{
		if (version == 0)
			return 1;
		return 2;
	}

	inline int to_base_map_format_version(int version)
	{
		return version;
	}
}

VA(0x00477cd0, 0x1c4)
t_adv_windmill::t_adv_windmill(std::string const& model_name)
	: t_owned_scriptable_adv_object(model_name)
{
	m_days_left = 0;
	reset();
}

// Dead in retail (never called).
t_material t_adv_windmill::get_material() const
{
	return m_production.material;
}

// Dead in retail (never called).
int t_adv_windmill::get_production()
{
	return m_production.amount;
}

int t_adv_windmill::get_version() const
{
	return k_version;
}

void t_adv_windmill::reset()
{
	randomize_production();
}

// Where the army has no hero, this returns without starting the music again; post_trigger of the
// map does it then, as at the dwelling.
VA(0x00477f70, 0x7ab)
void t_adv_windmill::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	t_sound_cache music = get_music_playing();

	if (army->is_local_human())
	{
		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
	}
	if (is_ally(army->get_owner(), get_owner()))
	{
		if (army->is_local_human())
		{
			ok_dialog(get_text("refused_ally"), get_dialog_bottom(point), get_name());
			play_music(music);
		}
		return;
	}
	if (army->get_owner_number() != get_owner_number())
	{
		if (army->get_living_hero_count() == 0)
		{
			if (army->is_local_human())
				ok_dialog(get_text("no_heroes"));
			return;
		}
		set_owner(army->get_owner_number());
	}
	if (army->get_owner() == 0)
	{
		if (army->is_local_human())
			play_music(music);
		return;
	}
	if (m_days_left == 0)
		get_owner()->gain(m_production.material, m_production.amount);
	if (!army->get_owner()->is_computer())
	{
		std::string                   text;
		std::string                   title; // Dead in retail (never used)
		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);

		if (m_days_left == 0)
		{
			dialog->add_material(m_production.material, m_production.amount, true, false);
			text = get_text("initial");
			text = replace_keywords(text, m_production.amount, m_production.material);
		}
		else
			text = get_text("empty");
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));
		dialog->run_modal();
		if (army->is_local_human())
			play_music(music);
	}
	if (m_days_left == 0)
		m_days_left = k_days_in_week;
}

// Retail bug: this runs after loading, too, and draws the production anew that
// read() has just read.
VA(0x00478720, 0xc4)
void t_adv_windmill::place(t_adventure_map& map, t_adv_map_point const& point)
{
	reset();
	t_owned_scriptable_adv_object::place(map, point);
}

VA(0x004787f0, 0x108)
void t_adv_windmill::process_new_day()
{
	if (m_days_left > 0)
		m_days_left--;
	if (m_days_left == 0 && get_owner_number() >= 0)
	{
		get_owner()->gain(m_production.material, m_production.amount);
		reset();
		m_days_left = k_days_in_week;
	}
}

void t_adv_windmill::randomize_production()
{
	switch (random(4))
	{
	case 0:
		m_production.material = k_crystal;
		break;
	case 1:
		m_production.material = k_sulfur;
		break;
	case 2:
		m_production.material = k_mercury;
		break;
	case 3:
		m_production.material = k_gems;
		break;
	}
	m_production.amount = random(3) + 4;
}

VA(0x00478900, 0x103)
bool t_adv_windmill::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 0 || version > k_version)
		return false;
	if (!t_owned_scriptable_adv_object::read(stream, type, to_base_save_format_version(version)))
		return false;
	if (version >= 1)
	{
		m_production.material = static_cast<t_material>(get<unsigned char>(stream));
		m_production.amount = get<unsigned char>(stream);
		m_days_left = get<unsigned char>(stream);
	}
	return true;
}

VA(0x00478a10, 0x66)
bool t_adv_windmill::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return t_owned_scriptable_adv_object::read_from_map(stream, handler, to_base_map_format_version(version));
}

VA(0x00478a80, 0xbd)
bool t_adv_windmill::write(std::streambuf& stream) const
{
	if (!t_owned_scriptable_adv_object::write(stream))
		return false;
	put<unsigned char>(stream, m_production.material);
	put<unsigned char>(stream, m_production.amount);
	put<unsigned char>(stream, m_days_left);
	return true;
}

VA(0x00478b40, 0x69)
float t_adv_windmill::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();

	if (army.get_living_hero_count() == 0)
		return 0.0f;

	t_material_values const& values = player->get_material_values();

	return values[m_production.material] * m_production.amount * 1.2f * ai.scale_for_aggression(player, get_owner());
}
