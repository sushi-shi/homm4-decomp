// Sends and receives the messages of a network game.
#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <list>
#include <map>
#include <memory>
#include <string>

#include "fixed_ints.h"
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
// DPNID_ALL_PLAYERS_GROUP.
u32 const k_all_network_players = 0;

// The number of nobody, or of nobody yet: DirectPlay gives no player the number of all.
u32 const k_no_network_player = 0;

// Hears what happens to a connection.
class t_notification_handler
{
public:
	virtual void connected(i32 result) = 0;
	virtual void disconnected(i32 result) = 0;
	virtual void create_player(u32 player_id) = 0;
	virtual void destroy_player(u32 player_id, u32 reason) = 0;
	virtual void receive(u32 player_id, u8* data, u32 size, u32 handle) = 0;
};

class t_network_manager : public t_notification_handler, public t_counted_object, public t_idle_processor
{
public:
	t_network_manager();
	virtual ~t_network_manager();

	void          add_message_processor(t_network_message_processor* processor);
	bool          create_peer(t_notification_handler* handler); // without a handler the manager itself hears what happens
	bool          enumerate_hosts(t_network_address const& address);
	u32 get_host_player_id() const;
	bool          get_local_ip_address(std::string& result) const;
	u32 get_local_player_id() const
	{
		return m_local_player_id;
	}
	i32  get_max_payload() const
	{
		return m_max_payload;
	}
	t_network_peer* get_peer() const;
	bool            get_player_name(u32 player_id, std::string& result) const;
	bool            is_active() const;
	void            kick_player(u32 player_id);
	void            remove_message_processor(t_network_message_processor* processor);
	// A message goes in one piece, or in pieces that DirectPlay can send at once.
	bool send(u32 player_id, t_counted_ptr<t_network_message> message, bool in_one_piece = false,
           bool returns_at_once = true);
	void set_accepting_players(bool accepting_players);
	void set_max_payload(i32 max_payload)
	{
		m_max_payload = max_payload;
	}
	bool start_host(std::string const& player_name, t_network_application_description const& description,
                 t_network_address const& address);
	bool start_join(std::string const& player_name, t_network_application_description const& description,
                 t_network_address const& address);
	void suspend_messages(bool suspended);
	void terminate();

	virtual void connected(i32 result);
	virtual void disconnected(i32 result);
	virtual void create_player(u32 player_id);
	virtual void destroy_player(u32 player_id, u32 reason);
	virtual void receive(u32 player_id, u8* data, u32 size, u32 handle);

protected:
	virtual void on_idle();

private:
	// A message of which not all pieces have arrived. It is compressed.
	struct t_partial_message
	{
		u32                  bytes_left;
		u32                  size; // when it is no longer compressed
		std::auto_ptr<t_memory_buffer> buffer;
	};

	typedef std::list<t_counted_ptr<t_network_message> > t_message_list;
	typedef std::map<u32, t_partial_message>   t_partial_message_map;
	typedef std::list<t_network_message_processor*>      t_processor_list;

	static long __stdcall DirectPlayMessageHandler(void* context, unsigned long message_id, void* message);

	i32 handle_message(u32 message_id, void* message);
	void add_message(t_counted_ptr<t_network_message> message);
	void disconnect();

	bool                           m_accepts_players;
	u32                  m_async_operation; // that DirectPlay has not finished
	t_notification_handler*        m_handler;
	bool                           m_is_connected;
	bool                           m_host_search_finished;
	std::list<t_network_host_info> m_hosts;       // Unused
	u32                  m_host_search_operation;
	t_partial_message_map          m_partial_messages; // by the number of the sender
	t_owned_ptr<t_network_lobby>   m_lobby;       // never set
	u32                  m_local_player_id;
	t_data_lock                    m_lock;        // of the messages
	i32                            m_max_payload; // the bytes in one piece of a message
	bool                           m_messages_suspended;
	t_owned_ptr<t_network_peer>    m_peer;
	t_message_list                 m_pending_messages;
	t_processor_list               m_processors;
};

void                             destroy_network_manager();
t_counted_ptr<t_network_manager> get_network_manager();

#endif
