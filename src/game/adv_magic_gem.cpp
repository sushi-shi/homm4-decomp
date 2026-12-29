#include "precompiled.h"

#include "adv_magic_gem.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "bitmap_group_cache.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

#include <assert.h>

namespace
{
	DATA_AT(0x00a8f078)
	t_register_with_type<t_adv_magic_gem> const k_registration(k_adv_object_magic_gem);

	// What the gem is worth to the computer. It counts the sapphire as 12 hit points and the ruby
	// as 2 to 4 points of damage; the hero gets 6 points of defense or of attack.
	float value_of_gem(t_creature_stack const& stack, t_magic_gem_type type)
	{
		t_hero const* hero = stack.get_const_hero();

		if (hero == NULL)
			return 0.0f;
		switch (type)
		{
			case k_opal_of_magic:
				return ai_value_of_additional_spell_points(hero, 6);
			case k_sapphire_of_health:
				return ai_value_of_additional_hit_points(hero, 12);
			case k_ruby_of_offense:
				return ai_value_of_additional_damage(&stack, 2, 4);
			case k_emerald_of_speed:
				return ai_value_of_additional_speed(&stack, 2);
			default:
				assert(false);
		}
		return 0.0f;
	}
}

t_bitmap_group_cache k_pick_hero_bitmaps("dialog.pick_hero");

VA(0x00445220, 0x11b)
t_adv_magic_gem::t_adv_magic_gem(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_stationary_adventure_object(model_name)
{
	m_type = static_cast<t_magic_gem_type>(type.major_subtype());
}

// An army has stepped on the gem. The player picks the hero in a dialog, and the gem goes only
// if the dialog is confirmed; an army without a hero gets a yes or no question, and yes removes
// the gem. For the computer the hero to whom the gem is worth most gets it; if it is worth
// nothing to any of them, the gem stays.
VA(0x004453d0, 0x408)
void t_adv_magic_gem::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	t_creature_array& creatures = army->get_creatures();
	t_player*         player = army->get_owner();

	if (player == NULL)
		return;

	bool                 is_human = !player->is_computer();
	t_hero*              best_hero = NULL;
	std::vector<t_hero*> heroes;
	bool                 has_heroes = false;
	float                best_value = 0.0f;
	int                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack& stack = creatures[i];
		t_hero*           hero = stack.get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (is_human)
			heroes.push_back(hero);
		else
		{
			float value = value_of_gem(stack, m_type);

			if (value > best_value)
			{
				best_value = value;
				best_hero = hero;
			}
		}
	}
	if (!is_human)
	{
		if (best_hero == NULL)
			return;
		give_hero_gem_bonus(best_hero, m_type, NULL);
		destroy();
		return;
	}
	if (!has_heroes)
	{
		std::string text;

		text = get_text("no heroes");
		if (yes_no_dialog(text, get_dialog_bottom(point), false))
			destroy();
		return;
	}

	t_counted_ptr<t_dialog_magic_gem> dialog;

	dialog = new t_dialog_magic_gem(frame);
	dialog->init_dialog(heroes, m_type, *this);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_power_up)->play(get_sound_volume());
	if (dialog->run_modal())
		destroy();
	play_music(music);
}

VA(0x004457e0, 0x43)
bool t_adv_magic_gem::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_type = static_cast<t_magic_gem_type>(get<int>(stream));
	return true;
}

bool t_adv_magic_gem::write(std::streambuf& stream) const
{
	put<int>(stream, m_type);
	return true;
}

VA(0x00445830, 0xb8)
float t_adv_magic_gem::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float best_value = 0.0f;
	int   i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];
		float                   value = value_of_gem(stack, m_type);

		if (value > best_value)
			best_value = value;
	}
	return best_value;
}
