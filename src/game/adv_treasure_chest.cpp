#include "precompiled.h"

#include "adv_treasure_chest.h"

#include "adv_object_model.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "artifact.h"
#include "basic_dialog.h"
#include "default_artifacts.h"
#include "hero.h"
#include "music.h"
#include "material.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "treasure_chest_window.h"
#include "treasure_subtype.h"

namespace
{
	DATA_AT(0x00a97f6c)
	t_object_registration<t_adv_treasure_chest> const k_registration(k_adv_object_treasure, k_treasure_chest_subtype);
}

VA(0x004748c0, 0x118)
t_adv_treasure_chest::t_adv_treasure_chest(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	m_artifact = k_artifact_none;
}

VA(0x00474a70, 0x600)
void t_adv_treasure_chest::give_artifact(t_army* army, t_level_map_point_2d point, t_direction direction,
                                         t_adventure_frame* frame)
{
	t_artifact artifact;

	artifact = get_default_artifact(m_artifact);
	if (army->get_owner()->is_computer())
	{
		ai_give_artifact_to_army(*army, artifact);
		return;
	}
	army->add(artifact);

	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	dialog->set_title(get_text("name"));
	text = get_text("Artifact");
	text = replace_keywords(text, "%an_artifact", artifact.get_name(true));
	dialog->set_text(text);
	dialog->add_artifact(artifact, 1, false);
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_treasure_chest)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x00475070, 0x386)
void t_adv_treasure_chest::give_gold(t_player* player, t_level_map_point_2d point)
{
	player->gain(k_gold, m_gold);
	if (player->is_computer())
		return;

	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	dialog->set_title(get_text("name"));
	text = get_text("creature_gold");
	text = replace_keywords(text, m_gold, k_gold);
	dialog->set_text(text);
	dialog->add_material(k_gold, m_gold, true, false);
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_treasure_chest)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

// A chest without gold holds an artifact. Otherwise the choice is the gold or experience, which
// is 500 less than the gold. An army without a living hero that may still gain experience gets
// the gold unasked, and the computer takes the gold only if it is worth more to it than the
// experience.
VA(0x00475400, 0x33f)
void t_adv_treasure_chest::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                            t_adventure_frame* frame)
{
	t_player* player = army->get_owner();
	bool      can_learn = false;
	int       i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = (*army)[i].get_hero();

		if (hero == NULL)
			continue;
		if (hero->is_dead())
			continue;
		if (!hero->can_add_experience(player))
			continue;
		can_learn = true;
	}
	if (m_gold == 0)
		give_artifact(army, point, direction, frame);
	else if (army->get_living_hero_count() == 0 || !can_learn)
		give_gold(player, point);
	else
	{
		t_player* player = army->get_owner();

		if (!player->is_computer())
		{
			t_counted_ptr<t_treasure_chest_window> window = new t_treasure_chest_window(frame, this);

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_treasure_chest)->play(get_sound_volume());

			int result = window->run_modal();

			play_music(music);
			if (result == t_treasure_chest_window::k_result_gold)
				player->gain(k_gold, m_gold);
			else
			{
				int experience = m_gold - k_gold_minus_experience;

				army->get_creatures().add_experience(experience, frame, true);
			}
		}
		else
		{
			int   experience = m_gold - k_gold_minus_experience;
			float gold_value = player->get_material_value(k_gold) * m_gold;
			float experience_value = ai_value_of_xp(army, experience);

			if (experience_value < gold_value)
				player->gain(k_gold, m_gold);
			else
				army->add_experience(experience, NULL, true);
		}
	}
	destroy();
	frame->update();
}

VA(0x00475740, 0x9e)
void t_adv_treasure_chest::initialize(t_adventure_map& map)
{
	int roll = random(10);

	switch (roll)
	{
		case 0:
		case 1:
		case 2:
			m_gold = 1000;
			break;
		case 3:
		case 4:
		case 5:
			m_gold = 1500;
			break;
		case 6:
		case 7:
		case 8:
			m_gold = 2000;
			break;
		case 9:
			m_artifact = map.get_random_artifact(k_artifact_treasure);
			m_gold = 0;
			break;
		default:
			m_gold = 1000;
			break;
	}
}

VA(0x004757e0, 0x69)
bool t_adv_treasure_chest::write(std::streambuf& stream) const
{
	put<t_artifact_type>(stream, m_artifact);
	put<int>(stream, m_gold);
	return true;
}

bool t_adv_treasure_chest::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_artifact = static_cast<t_artifact_type>(get<int>(stream));
	m_gold = get<int>(stream);
	return true;
}

VA(0x00475850, 0x40)
float t_adv_treasure_chest::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();
	float     gold_value = player->get_material_value(k_gold) * 1500.0f * 0.9f;

	return gold_value + player->ai_get_artifact_value(k_artifact_treasure) * 0.1f;
}
