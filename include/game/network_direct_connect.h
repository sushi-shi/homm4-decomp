// The dialog that asks for the address of a network game.
#ifndef NETWORK_DIRECT_CONNECT_H
#define NETWORK_DIRECT_CONNECT_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "window.h"

#include <string>

class t_button;
class t_text_edit_window;

class t_network_direct_connect : public t_window
{
public:
	enum t_result // what run_modal() returns, 0 after a cancel; the name is ours
	{
		k_result_ok = 1
	};

	t_network_direct_connect(t_window* parent);

	std::string const& get_ip_address() const;

protected:
	void           cancel_clicked(t_button* button);
	void           create_text();
	t_screen_point find_location(std::string const& name) const;
	void           ok_clicked(t_button* button);

	t_counted_ptr<t_window>      m_background;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_handler_1<t_button*>       m_unknown_d0; // Dead in retail (never used): the constructor shows it, nothing names it
	std::string                  m_ip_address;
	t_text_edit_window*          m_ip_address_window;
}; // SIZE(t_network_direct_connect, 0xe8)

#endif
