// Sends and receives the messages of a network game.
//
// Evidence: the bases stand in the constructor (0x007a76e0) and in the function table (0x0098d3a0).
// The names of the members are ours, those of most functions are proposals of homm4-symbols.
#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <list>
#include <map>
#include <memory>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"
#include "data_lock.h"
#include "idle_processor.h"
#include "memory_buffer.h"
#include "network_host_info.h"
#include "network_lobby.h"
#include "network_message.h"
#include "owned_ptr.h"

class t_network_application_description;
class t_network_message_processor;
class t_network_peer;

// The number of all players of a game, for send(). It is that of DirectPlay, whose header calls it
// DPNID_ALL_PLAYERS_GROUP. The name is ours.
unsigned long const k_all_network_players = 0;

// The number of nobody, or of nobody yet: DirectPlay gives no player the number of all. The name is
// ours.
unsigned long const k_no_network_player = 0;

// Hears what happens to a connection.
//
// Evidence: the type information has the class. In the debug build t_network_session has functions
// of these names for the same events of CommSession.
class t_notification_handler
{
public:
	virtual void connected(long result) = 0;
	virtual void disconnected(long result) = 0;
	virtual void create_player(unsigned long player_id) = 0;
	virtual void destroy_player(unsigned long player_id, unsigned long reason) = 0;
	virtual void receive(unsigned long player_id, unsigned char* data, unsigned long size, unsigned long handle) = 0;
}; // SIZE(t_notification_handler, 0x4)

class t_network_manager : public t_notification_handler, public t_counted_object, public t_idle_processor
{
public:
	t_network_manager();
	virtual ~t_network_manager();

	void          add_message_processor(t_network_message_processor* processor);
	bool          create_peer(t_notification_handler* handler); // without a handler the manager itself hears what happens
	bool          enumerate_hosts(t_network_address const& address);
	unsigned long get_host_player_id() const;
	bool          get_local_ip_address(std::string& result) const;
	unsigned long get_local_player_id() const
	{
		return m_local_player_id;
	}
	int  get_max_payload() const
	{
		return m_max_payload;
	}
	t_network_peer* get_peer() const;
	bool            get_player_name(unsigned long player_id, std::string& result) const;
	bool            is_active() const;
	void            kick_player(unsigned long player_id);
	void            remove_message_processor(t_network_message_processor* processor);
	// A message goes in one piece, or in pieces that DirectPlay can send at once.
	bool send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool in_one_piece = false,
	          bool returns_at_once = true);
	void set_accepting_players(bool accepting_players);
	void set_max_payload(int max_payload)
	{
		m_max_payload = max_payload;
	}
	bool start_host(std::string const& player_name, t_network_application_description const& description,
	                t_network_address const& address);
	bool start_join(std::string const& player_name, t_network_application_description const& description,
	                t_network_address const& address);
	void suspend_messages(bool suspended);
	void terminate();

	virtual void connected(long result);
	virtual void disconnected(long result);
	virtual void create_player(unsigned long player_id);
	virtual void destroy_player(unsigned long player_id, unsigned long reason);
	virtual void receive(unsigned long player_id, unsigned char* data, unsigned long size, unsigned long handle);

protected:
	virtual void on_idle();

private:
	// A message of which not all pieces have arrived. It is compressed.
	struct t_partial_message
	{
		unsigned long                  bytes_left;
		unsigned long                  size; // when it is no longer compressed
		std::auto_ptr<t_memory_buffer> buffer;
	};

	typedef std::list<t_counted_ptr<t_network_message> > t_message_list;
	typedef std::map<unsigned long, t_partial_message>   t_partial_message_map;
	typedef std::list<t_network_message_processor*>      t_processor_list;

	static long __stdcall DirectPlayMessageHandler(void* context, unsigned long message_id, void* message);

	long handle_message(unsigned long message_id, void* message);
	void add_message(t_counted_ptr<t_network_message> message);
	void disconnect();

	bool                           m_accepts_players;
	unsigned long                  m_async_operation; // that DirectPlay has not finished
	t_notification_handler*        m_handler;
	bool                           m_is_connected;
	bool                           m_host_search_finished;
	std::list<t_network_host_info> m_hosts;       // Dead in retail (never used)
	unsigned long                  m_host_search_operation;
	t_partial_message_map          m_partial_messages; // by the number of the sender
	t_owned_ptr<t_network_lobby>   m_lobby;       // never set
	unsigned long                  m_local_player_id;
	t_data_lock                    m_lock;        // of the messages
	int                            m_max_payload; // the bytes in one piece of a message
	bool                           m_messages_suspended;
	t_owned_ptr<t_network_peer>    m_peer;
	t_message_list                 m_pending_messages;
	t_processor_list               m_processors;
};

void                             destroy_network_manager();
t_counted_ptr<t_network_manager> get_network_manager();

#endif
