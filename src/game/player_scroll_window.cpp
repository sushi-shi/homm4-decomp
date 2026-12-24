#include "precompiled.h"

#include "player_scroll_window.h"

#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "keyword_replacer.h"
#include "network_manager.h"
#include "player.h"
#include "va.h"

DATA(0x00ac14b0)
static t_external_string const k_text_player("multiplayer_player_scroll");

static int const k_border_width = 20;

VA(0x007e5c00, 0x19)
t_player_scroll_window::t_player_scroll_window()
{
}

VA(0x007e5c30, 0x50)
void t_player_scroll_window::init(t_screen_point point, t_window* parent, t_player const* player)
{
	t_scroll_window::init(point, parent, -1);
	m_closed_width += k_border_width;
	set_click_handler(bound_handler(*this, &t_player_scroll_window::clicked));
	set_player(player);
}

VA(0x007e5c80, 0x2c4)
void t_player_scroll_window::set_player(t_player const* player)
{
	std::string name;

	if (player->is_computer())
		name = get_player_color_name(player->get_color());
	else if (!get_network_manager()->get_player_name(player->get_network_id(), name))
		name = player->get_name();
	set_text(replace_keywords(k_text_player, "%player%", format_string("\n%s", name.c_str())));

	t_pixel_24 color;

	switch (player->get_color())
	{
	case k_player_red:
		color = t_pixel_24(255, 0, 0);
		break;
	case k_player_blue:
		color = t_pixel_24(0, 0, 255);
		break;
	case k_player_green:
		color = t_pixel_24(0, 128, 0);
		break;
	case k_player_orange:
		color = t_pixel_24(255, 128, 0);
		break;
	case k_player_purple:
		color = t_pixel_24(255, 0, 255);
		break;
	case k_player_teal:
		color = t_pixel_24(0, 175, 175);
		break;
	default:
		color = t_pixel_24(0, 0, 0);
		break;
	}
	set_color(color);
	if (m_state != k_state_open)
	{
		m_state = k_state_opening;
		if (!is_active())
			resume_idle_processing();
	}
}

VA(0x007e5f50, 0x3c)
void t_player_scroll_window::clicked()
{
	switch (m_state)
	{
	case k_state_closing:
	case k_state_closed:
		m_state = k_state_opening;
		break;
	case k_state_open:
	case k_state_opening:
		m_state = k_state_closing;
		break;
	}
	if (!is_active())
		resume_idle_processing();
}
