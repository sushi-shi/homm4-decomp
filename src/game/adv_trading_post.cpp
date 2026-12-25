#include "precompiled.h"

#include "adv_trading_post.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "army.h"
#include "dialog_marketplace.h"
#include "external_string.h"
#include "music.h"
#include "object_registration.h"
#include "sound.h"
#include "sound_configurations.h"
#include "va.h"

namespace
{
	DATA(0x00a97f5c)
	t_object_registration<t_adv_trading_post> k_registration(k_adv_object_trading_post);
}

VA(0x00473e50, 0x111)
t_adv_trading_post::t_adv_trading_post(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

DATA(0x00a97f48)
static t_external_string const k_trading_post_help("trading_post.misc");

// Retail bug: where the marketplace explains how to trade, this window has its own name once more,
// because the text trading_post.misc is nothing else.
VA(0x00474110, 0x236)
void t_adv_trading_post::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	t_dialog_marketplace* dialog = new t_dialog_marketplace(frame, frame);

	dialog->init_dialog(frame, get_text("name"), k_trading_post_help, 2);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_marketplace)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}
