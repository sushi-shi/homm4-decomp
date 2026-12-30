// The connection of this computer to the others of a network game.
//
// The original has DirectPlay behind this class. The port has nothing yet that carries the game's messages
// (docs/porting.md, Network): no peer can be made, and what a transport would do is left out. What the game does
// with a message that arrives is in t_network_manager, which a transport tells through t_notification_handler.
#ifndef NETWORK_PEER_H
#define NETWORK_PEER_H

#include <fstream>
#include <list>
#include <map>
#include <memory>
#include <ostream>
#include <string>

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "data_lock.h"
#include "network_application_description.h"
#include "network_host_info.h"
#include "network_message.h"
#include "network_player_info.h"
#include "owned_ptr.h"

// For the texts of the logs.
inline std::ostream& operator<<(std::ostream& stream, std::string const& text)
{
	return stream << text.c_str();
}

extern bool          g_network_log_enabled;
extern std::ofstream g_network_send_log;
extern std::ofstream g_network_receive_log;

// What t_notification_handler::connected hears: DirectPlay's numbers for a connection that stands and for a wrong
// password.
i32 const k_network_connected = 0;
i32 const k_network_invalid_password = 0x80158410;

// The number of an operation that DirectPlay goes on with after the call, while none runs.
u32 const k_no_async_operation = 0;

class t_network_peer
{
public:
	typedef std::list<t_network_host_info> t_host_list;
	typedef std::map<u32, t_network_player_info> t_player_map;

	t_network_peer(); // throws t_constructor_failure<t_network_peer>

	bool cancel_async_operation(u32 operation);
	bool connect(t_network_application_description const& description, t_network_address const& address,
              u32* operation) const;
	bool set_player_name(std::string const& name);
	bool host(t_network_application_description const& description, t_network_address const& address) const;
	// A message in pieces is put together again by the manager of the receiver.
	bool send(u32 player_id, t_counted_ptr<t_network_message> message, bool in_one_piece, bool returns_at_once);
	bool get_player_info(u32 player_id, t_network_player_info& result) const;
	bool set_application_description(t_network_application_description const& description) const;
	bool enumerate_hosts(t_network_address const& address, u32* operation);
	t_network_player_info                            add_player(u32 player_id);
	void                                             remove_player(u32 player_id);
	void                                             lock(bool locked); // the lists of hosts and players
	t_player_map const&                              get_players() const;
	std::unique_ptr<t_network_application_description> get_application_description() const;
	void                                             destroy_peer(u32 player_id);
	void                                             set_host_player_id(u32 player_id);
	u32                                    get_host_player_id() const;
	t_host_list const&                               get_hosts() const;

private:
	t_host_list                   m_hosts;
	u32                 m_host_player_id;
	t_data_lock                   m_lock;
	t_player_map                  m_players;
};

#endif
