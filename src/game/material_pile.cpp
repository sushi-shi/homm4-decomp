#include "precompiled.h"

#include "material_pile.h"

#include "adv_object_model.h"
#include "adv_object_strings.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "army.h"
#include "format_string.h"
#include "material_names.h"
#include "mouse_event.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "timed_window.h"
#include "va.h"

namespace
{
	DATA(0x00a7309c)
	static char const* k_model_names[k_material_count] =
	{
		"resources.gold",
		"resources.wood",
		"resources.ore",
		"resources.crystal",
		"resources.sulfur",
		"resources.mercury",
		"resources.gem"
	};

	int const k_text_duration = 3000; // in milliseconds
	int const k_text_drift_delay = 100;

	int pick_material_amount(t_material material)
	{
		int result;

		assert(material >= 0 && material < k_material_count);
		switch (material)
		{
		case k_gold:
			result = random(4, 8) * 100;
			break;
		case k_wood:
		case k_ore:
			result = random(4, 8);
			break;
		case k_crystal:
		case k_sulfur:
		case k_mercury:
		case k_gems:
			result = random(2, 4);
			break;
		default:
			assert(false);
		}
		return result;
	}

	DATA(0x00abe860)
	t_object_registration<t_material_pile> const k_registration(k_adv_object_material_pile);
	DATA(0x00abe85c)
	t_object_registration<t_random_material_pile> const k_random_registration(k_adv_object_random_material_pile);
}

VA(0x00790fc0, 0x25c)
t_material_pile::t_material_pile(t_material material)
	: t_stationary_adventure_object(k_model_names[material])
{
	m_contents.material = material;
	m_contents.amount = pick_material_amount(m_contents.material);
}

VA(0x007912b0, 0x214)
t_material_pile::t_material_pile(t_stationary_adventure_object const& object)
	: t_stationary_adventure_object(object)
{
	t_adv_object_model const& model = get_model(); // Dead in retail (never read)

	m_contents.material = t_material(get_major_subtype());
	m_contents.amount = pick_material_amount(m_contents.material);
}

VA(0x007914d0, 0x3b7)
void t_material_pile::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	player->gain(m_contents.material, m_contents.amount);
	if (!army->get_owner()->is_computer())
	{
		// A text that rises from the pile.
		t_adventure_map*        map = frame->get_map();
		t_adventure_map_window* window = frame->get_map_window();
		t_screen_point          screen_point;
		std::string             text;
		t_timed_window*         timed_window;

		screen_point = get_screen_point(*map, *this, get_position()) - window->get_view_pos();
		timed_window = new t_timed_window(screen_point, window, k_text_duration, t_screen_point(-1, -1), k_text_drift_delay);
		text = format_string("+%i ", m_contents.amount) + get_material_name(m_contents.material);

		t_text_window* text_window
			= new t_text_window(get_font(25), t_screen_point(0, 0), timed_window, text, t_pixel_24(255, 255, 255));

		text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
		frame->update_funds();

		t_adventure_sound_type sound
			= t_adventure_sound_type(k_adventure_sound_pick_up + random(0, 5));

		get_adventure_sound(sound)->play(get_sound_volume());
	}
	destroy();
}

VA(0x00791890, 0x230)
void t_material_pile::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text = get_string(get_type(), "help");

	if (text.empty())
		return;
	text = replace_keywords(text, "%material_name", get_name());
	show_popup_text(text, event.screen_point);
}

VA(0x00791ac0, 0x28)
float t_material_pile::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player const* player = army.get_owner();

	float           result = player->get_material_value(m_contents.material) * m_contents.amount;

	return result;
}

VA(0x00791af0, 0x16)
bool t_material_pile::write(std::streambuf& stream) const
{
	::write(stream, &m_contents, sizeof(m_contents));
	return true;
}

VA(0x00791b10, 0x16)
bool t_material_pile::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	::read(stream, &m_contents, sizeof(m_contents));
	return true;
}

VA(0x00791b30, 0x111)
t_random_material_pile::t_random_material_pile(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00791ce0, 0x9d)
void t_random_material_pile::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_material       material = random(k_material_count);
	t_material_pile* pile = new t_material_pile(material);

	pile->place(map, point);
}
