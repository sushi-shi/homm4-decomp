#include "precompiled.h"

#include "network_direct_connect.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "configuration.h"
#include "external_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_code.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "text_window.h"

#include "va.h"

DATA(0x00ab94b8)
static std::string const k_product_name = "HoMM4"; // not used, but the original constructs it
DATA(0x00ab94a8)
static std::string const k_ip_address_value_name = "Multiplayer_IP";
DATA(0x00ab94a0)
static t_bitmap_group_cache k_direct_connect_bitmaps("dialog.multiplayer.directconnect_noport");
DATA(0x00ab9490)
static t_button_cache k_button("large_button");
DATA(0x00ab9478)
static t_external_string const k_text_connect("directconnect_connect");
DATA(0x00ab9460)
static t_external_string const k_text_cancel("directconnect_cancel");
DATA(0x00ab9448)
static t_external_string const k_text_ip_address("directconnect_ip_address");
DATA(0x00ab9430)
static t_external_string const k_text_title("main_menu_direct_connect_game");

static int const k_drop_shadow_size = 5;

VA(0x006c9140, 0x660)
t_network_direct_connect::t_network_direct_connect(t_window* parent)
	: t_window(k_invisible, parent)
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("shared");
	t_screen_rect       parent_rect;
	t_button*           button;

	parent_rect = parent->get_client_rect();
	m_bitmaps = k_direct_connect_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += t_screen_point((parent_rect.width() - rect.width()) / 2, (parent_rect.height() - rect.height()) / 2);
	rect.right += k_drop_shadow_size;
	rect.bottom += k_drop_shadow_size;
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this, true);
	m_background->set_drop_shadow(true);
	button = new t_button(k_button.get(), find_location("cancel_button"), this, k_text_cancel);
	button->set_click_handler(bound_handler(*this, &t_network_direct_connect::cancel_clicked));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape, 0));
	button = new t_button(k_button.get(), find_location("OK_button"), this, k_text_connect);
	button->set_click_handler(bound_handler(*this, &t_network_direct_connect::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter, 0));
	create_text();
	init(rect);
}

void t_network_direct_connect::cancel_clicked(t_button* button)
{
	close(true);
}

VA(0x006c98d0, 0x16b)
void t_network_direct_connect::ok_clicked(t_button* button)
{
	m_ip_address = m_ip_address_window->get_text();
	set_config_value(k_ip_address_value_name.c_str(), m_ip_address, true);
	m_modal_result = 1;
	close(true);
}

VA(0x006c9a40, 0x12e)
t_screen_point t_network_direct_connect::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());


	return m_background->to_client(layer->get_rect().top_left());
}

VA(0x006c9b70, 0x6f7)
void t_network_direct_connect::create_text()
{
	t_help_block const&     help = get_help_block("multiplayer_directconnect");
	t_screen_point          offset = -m_background->get_screen_rect().top_left();
	t_counted_ptr<t_window> window; // not used, but the numbers of the exception states show it
	t_screen_rect           rect;
	t_text_window*          text_window;

	rect = m_bitmaps->find("IPAddress.Text")->get_rect() + offset;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_ip_address,
	                                t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(text_window, help, "ip_address");
	text_window->set_center_horizontal(true);
	rect = m_bitmaps->find("Title")->get_rect() + offset;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_title,
	                                t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal(true);
	rect = m_bitmaps->find("IPAddress.Full")->get_rect();
	m_ip_address_window = new t_text_edit_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_ip_address_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_ip_address_window, help, "ip_address");

	std::string address;

	get_config_value(k_ip_address_value_name.c_str(), address, true);
	m_ip_address_window->set_text(address);
}

VA(0x006ca270, 0x7)
std::string const& t_network_direct_connect::get_ip_address() const
{
	return m_ip_address;
}
