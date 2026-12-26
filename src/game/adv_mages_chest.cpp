#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the classes are named here in the order in which the
// original has their adjustors and type information. Nothing else in this file asks for it.
class t_adv_travelers_backpack;
class t_adv_mages_chest;
class t_adv_skeleton;
class t_adv_shipwreck_survivor;

#include "adv_mages_chest.h"

#include "adv_object_model.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "artifact.h"
#include "artifact_properties.h"
#include "basic_dialog.h"
#include "bitmap_layer_cache_window.h"
#include "default_artifacts.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	DATA_AT(0x00a8f048)
	t_object_registration<t_adv_mages_chest> const k_registration(k_adv_object_treasure, 1);
}

VA(0x00443c70, 0x111)
t_adv_mages_chest::t_adv_mages_chest(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00443e20, 0x685)
void t_adv_mages_chest::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                         t_adventure_frame* frame)
{
	t_player*  player = army->get_owner(); // Dead in retail (never read)
	t_artifact artifact;

	artifact = get_default_artifact(m_artifact);
	destroy();
	if (!army->get_owner()->is_computer())
	{
		army->add(artifact);

		std::string                                text;
		// Dead in retail (never used):
		//
		// Evidence: this function clears it at +0x68 of the frame and gives it an
		// exception state of its own (7) between text and icon; the debug build calls a
		// constructor and a destructor there.
		t_counted_ptr<t_bitmap_layer_cache_window> icon_window;
		t_cached_ptr<t_bitmap_layer>               icon = get_icon(m_artifact);
		t_basic_dialog*                            dialog = new t_basic_dialog(0);

		text = get_text("Initial");
		text = replace_keywords(text, "%artifact_name", artifact.get_name(false));
		text = replace_keywords(text, "%an_artifact", artifact.get_name(true));
		dialog->set_text(text);
		dialog->add_artifact(artifact, 1, false);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}
	else
		ai_give_artifact_to_army(*static_cast<t_creature_array*>(army), artifact);
}

VA(0x004444b0, 0x15)
void t_adv_mages_chest::initialize(t_adventure_map& map)
{
	m_artifact = map.get_random_artifact(k_artifact_minor);
}

bool t_adv_mages_chest::write(std::streambuf& stream) const
{
	put<t_artifact_type>(stream, m_artifact);
	return true;
}

bool t_adv_mages_chest::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	m_artifact = get<t_artifact_type>(stream);
	return true;
}

VA(0x004444d0, 0x22d)
void t_adv_mages_chest::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();

	if (level < k_mastery_basic)
	{
		t_stationary_adventure_object::right_click(event, frame);
		return;
	}

	std::string text = get_text("scouting");

	text = replace_keywords(text, get_default_artifact(m_artifact));
	show_popup_text(text, event.screen_point);
}

VA(0x00444700, 0x1f)
float t_adv_mages_chest::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return army.get_owner()->ai_get_artifact_value(k_artifact_minor);
}

namespace
{
	DATA_AT(0x00a8f044)
	t_object_registration<t_adv_shipwreck_survivor> const k_survivor_registration(k_adv_object_shipwreck_survivor);
}

void t_adv_shipwreck_survivor::initialize(t_adventure_map& map)
{
	m_artifact = map.get_random_artifact(k_artifact_treasure);
}

int t_adv_shipwreck_survivor::get_version() const
{
	return 1;
}

VA(0x00444740, 0x4b)
bool t_adv_shipwreck_survivor::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version > 0)
		m_artifact = get<t_artifact_type>(stream);
	return true;
}

namespace
{
	DATA_AT(0x00a8f040)
	t_object_registration<t_adv_travelers_backpack> const k_backpack_registration(k_adv_object_treasure, 0);
}

VA(0x004447b0, 0x15)
void t_adv_travelers_backpack::initialize(t_adventure_map& map)
{
	m_artifact = map.get_random_artifact(k_artifact_item);
}

namespace
{
	DATA_AT(0x00a8f03c)
	t_object_registration<t_adv_skeleton> const k_skeleton_registration(k_adv_object_corpse);
}

VA(0x004447f0, 0x15)
void t_adv_skeleton::initialize(t_adventure_map& map)
{
	m_artifact = map.get_random_artifact(k_artifact_treasure);
}
