#include "precompiled.h"

#include "adv_sign.h"

#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "external_string.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	int const k_map_version = 1;
	int const k_version = 2;

	t_object_registration<t_adv_sign> k_registration(k_adv_object_sign);

	t_external_string const k_text_blank_message("blank_message.misc");
}

VA(0x0046d950, 0x15f)
t_adv_sign::t_adv_sign(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_text(k_text_blank_message)
{
}

// Retail bug: the sound that is heard is that of the shipyard, see t_dialog_sound_type.
VA(0x0046db80, 0x230)
void t_adv_sign::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                  t_adventure_frame* frame)
{
	if (army->get_owner() == NULL || army->get_owner()->is_computer())
		return;

	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);

	m_was_read[army->get_owner_number()] = true;
	dialog->set_text(m_text, k_justify_left);
	dialog->add_ok_button();
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->open();

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_sign)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

int t_adv_sign::get_version() const
{
	return k_version;
}

VA(0x0046ddb0, 0x69)
bool t_adv_sign::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version >= 1)
		read_string16(stream, m_text);
	return true;
}

VA(0x0046de20, 0x35)
bool t_adv_sign::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version >= 1)
		read_string16(stream, m_text);
	if (version >= 2)
		m_was_read.read(stream);
	return true;
}

VA(0x0046de60, 0x52)
bool t_adv_sign::write(std::streambuf& stream) const
{
	write_string16(stream, m_text);
	m_was_read.write(stream);
	return true;
}

VA(0x0046dec0, 0xf3)
void t_adv_sign::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_skill_mastery level = get_information_level();
	int             player_number = get_map()->get_local_player_number();

	if (level >= k_mastery_basic)
		m_was_read[player_number] = true;
	if (!m_was_read[player_number])
	{
		t_stationary_adventure_object::right_click(event, frame);
		return;
	}
	show_popup_text(m_text, event.screen_point);
}
