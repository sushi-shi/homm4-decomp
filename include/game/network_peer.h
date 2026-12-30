// The connection of this computer to the others of a network game, through DirectPlay.
//
// Evidence: the type information of the exception that the constructor throws names the class. The
// names of its members are ours.
#ifndef NETWORK_PEER_H
#define NETWORK_PEER_H

#include <fstream>
#include <list>
#include <map>
#include <memory>
#include <ostream>
#include <string>

#include "counted_ptr.h"
#include "data_lock.h"
#include "network_application_description.h"
#include "network_host_info.h"
#include "network_message.h"
#include "network_player_info.h"
#include "owned_ptr.h"

struct _DPNMSG_ENUM_HOSTS_RESPONSE;
struct IDirectPlay8Peer;

// For the texts of the logs.
inline std::ostream& operator<<(std::ostream& stream, std::string const& text)
{
	return stream << text.c_str();
}

extern bool          g_network_log_enabled;
extern std::ofstream g_network_send_log;
extern std::ofstream g_network_receive_log;

// The number of an operation that DirectPlay goes on with after the call, while none runs. The name
// is ours.
unsigned long const k_no_async_operation = 0;

class t_network_peer
{
public:
	typedef long(__stdcall* t_message_handler)(void* context, unsigned long message_id, void* message);
	typedef std::list<t_network_host_info> t_host_list;
	typedef std::map<unsigned long, t_network_player_info> t_player_map;

	t_network_peer(t_message_handler handler, void* context);
	~t_network_peer();

	bool cancel_async_operation(unsigned long operation);
	bool connect(t_network_application_description const& description, t_network_address const& address,
	             unsigned long* operation) const;
	bool set_player_name(std::string const& name);
	bool host(t_network_application_description const& description, t_network_address const& address) const;
	// A message in pieces is put together again by the manager of the receiver.
	bool send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool in_one_piece, bool returns_at_once);
	bool get_player_info(unsigned long player_id, t_network_player_info& result) const;
	void add_host(_DPNMSG_ENUM_HOSTS_RESPONSE const* message);
	bool set_application_description(t_network_application_description const& description) const;
	bool enumerate_hosts(t_network_address const& address, unsigned long* operation);
	t_network_player_info                            add_player(unsigned long player_id);
	void                                             remove_player(unsigned long player_id);
	void                                             lock(bool locked); // the lists of hosts and players
	t_player_map const&                              get_players() const;
	std::auto_ptr<t_network_application_description> get_application_description() const;
	void                                             destroy_peer(unsigned long player_id);
	void                                             set_host_player_id(unsigned long player_id);
	unsigned long                                    get_host_player_id() const;
	t_host_list const&                               get_hosts() const;

private:
	void close();

	t_host_list                   m_hosts;
	unsigned long                 m_host_player_id;
	t_data_lock                   m_lock;
	IDirectPlay8Peer*             m_peer;
	t_player_map                  m_players;
	t_owned_array<unsigned short> m_player_name;
}; // SIZE(t_network_peer, 0x2c)

#endif
