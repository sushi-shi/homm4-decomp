#include "precompiled.h"

#include "network_peer.h"

#include <algorithm>
#include <dplay8.h>
#include <iostream>
#include <string.h>

#include "constructor_failure.h"
#include "expansion_version.h"
#include "format_string.h"
#include "game_time.h"
#include "network_manager.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "zlib.h"

DATA_AT(0x00ac01a8)
std::ofstream g_network_send_log;
DATA_AT(0x00ac0118)
std::ofstream g_network_receive_log;
DATA_AT(0x00ac0236)
bool g_network_log_enabled = false;

VA(0x007aa580, 0x240)
t_network_peer::t_network_peer(t_message_handler handler, void* context)
	: m_host_player_id(k_no_network_player)
{
	HRESULT result = CoCreateInstance(CLSID_DirectPlay8Peer, NULL, CLSCTX_INPROC_SERVER, IID_IDirectPlay8Peer,
	                                  reinterpret_cast<void**>(&m_peer));

	if (FAILED(result))
		throw t_constructor_failure<t_network_peer>();
	result = m_peer->Initialize(context, handler, 0);
	if (FAILED(result))
		throw t_constructor_failure<t_network_peer>();
	g_network_log_enabled = true;
	g_network_send_log.open("net_send.log");
	g_network_receive_log.open("net_receive.log");
}

VA(0x007aaa20, 0x1a4)
t_network_peer::~t_network_peer()
{
	g_network_log_enabled = false;
	g_network_send_log.close();
	g_network_receive_log.close();
	close();
}

void t_network_peer::close()
{
	if (m_peer != NULL)
	{
		m_peer->Close(0);
		m_peer->Release();
		m_peer = NULL;
	}
}

VA(0x007aabd0, 0x2c)
bool t_network_peer::cancel_async_operation(unsigned long operation)
{
	if (m_peer == NULL || operation == k_no_async_operation)
		return false;
	return SUCCEEDED(m_peer->CancelAsyncOperation(operation, DPNCANCEL_ALL_OPERATIONS));
}

VA(0x007aac00, 0x4e)
bool t_network_peer::connect(t_network_application_description const& description, t_network_address const& address,
                             unsigned long* operation) const
{
	if (m_peer == NULL)
		return false;

	HRESULT result = m_peer->Connect(description.get_description(), address.get_address(), NULL, NULL, NULL, NULL, 0, NULL, NULL, operation,
	                                 DPNCONNECT_OKTOQUERYFORADDRESSING);

	return SUCCEEDED(result);
}

VA(0x007aac50, 0xb8)
bool t_network_peer::set_player_name(std::string const& name)
{
	if (m_peer == NULL)
		return false;

	int length = name.length();

	m_player_name.reset(new unsigned short[length + 1]);
	std::copy(name.begin(), name.end(), m_player_name.get());
	m_player_name[length] = 0;

	DPN_PLAYER_INFO info;

	memset(&info, 0, sizeof(info));
	info.dwSize = sizeof(info);
	info.dwInfoFlags = DPNINFO_NAME;
	info.pwszName = m_player_name.get();
	return SUCCEEDED(m_peer->SetPeerInfo(&info, NULL, NULL, DPNSETPEERINFO_SYNC));
}

VA(0x007aad10, 0x43)
bool t_network_peer::host(t_network_application_description const& description, t_network_address const& address) const
{
	if (m_peer == NULL)
		return false;

	HRESULT result = m_peer->Host(description.get_description(), address.get_address_list(), 1, NULL, NULL, NULL,
	                              DPNHOST_OKTOQUERYFORADDRESSING);

	return SUCCEEDED(result);
}

// Retail bug: compress2 may fill the whole buffer behind the five bytes in front of the message.
VA(0x007aad60, 0x7ca)
bool t_network_peer::send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool in_one_piece,
                          bool returns_at_once)
{
	if (m_peer == NULL)
		return false;

	int                 size = message->size();
	int                 buffer_size = size + 100;
	t_owned_array<char> buffer(new char[buffer_size]);
	char*               data = buffer.get();

	// What goes over the line, with the number of each byte above it:
	//
	//     in one piece    0   1      5
	//                     +---+------+------------------------
	//                     | 0 | size | the message, compressed
	//                     +---+------+------------------------
	//
	//     in pieces       0   1                 5      9
	//                     +---+-----------------+------+-----------------------------
	//       the first     | 1 | compressed_size | size | the first max_payload bytes
	//                     +---+-----------------+------+-----------------------------
	//       the others    | 1 | the next max_payload bytes
	//                     +---+--------------------------------
	//
	// The size is that of the message before it was compressed. The pieces share one compressed
	// message, and the last of them has what is left of it.
	if (in_one_piece)
	{
		*reinterpret_cast<bool*>(data) = false;
		data++;
		*reinterpret_cast<int*>(data) = size;
		data += sizeof(int);
	}

	unsigned long compressed_size = buffer_size;

	compress2(reinterpret_cast<unsigned char*>(data), &compressed_size,
	          reinterpret_cast<unsigned char*>(message->get_buffer()), size, Z_BEST_COMPRESSION);

	DPN_BUFFER_DESC description;

	if (in_one_piece)
	{
		DPNHANDLE operation;

		description.dwBufferSize = compressed_size + sizeof(bool) + sizeof(int);
		description.pBufferData = reinterpret_cast<BYTE*>(buffer.get());
		if (g_network_log_enabled)
		{
			g_network_send_log << format_string("Sending unfragmented message *%d*: (%d) - %d\n", get_time() / 100, player_id,
			                                    description.dwBufferSize);
			g_network_send_log.flush();
		}

		HRESULT result = m_peer->SendTo(player_id, &description, 1, 0, NULL, &operation,
		                                DPNSEND_GUARANTEED | DPNSEND_NOLOOPBACK | DPNSEND_PRIORITY_HIGH);

		if (FAILED(result))
		{
			ok_dialog("Debug : Transmission Error");
			return false;
		}
		return true;
	}

	int max_payload = get_network_manager()->get_max_payload();
	int piece_count = compressed_size / max_payload;

	if (compressed_size % max_payload != 0)
		piece_count++;

	int bytes_left = compressed_size;

	if (g_network_log_enabled)
	{
		g_network_send_log << format_string("Sending fragmented message *%d*: [Target:%d] [Payloads:%d] [Size:%d]\n",
		                                    get_time() / 100, player_id, piece_count, compressed_size);
		g_network_send_log.flush();
	}
	for (int i = 0; i < piece_count; i++)
	{
		t_memory_buffer piece;

		piece << true;
		if (i == 0)
		{
			piece << compressed_size;
			piece << size;
		}

		int count = max_payload;

		if (count > bytes_left)
			count = bytes_left;
		bytes_left -= count;
		piece.sputn(data, count);
		data += count;
		description.dwBufferSize = piece.size();
		description.pBufferData = reinterpret_cast<BYTE*>(piece.get_buffer());

		DPNHANDLE operation;
		HRESULT   result;

		if (returns_at_once)
			result = m_peer->SendTo(player_id, &description, 1, 0, NULL, &operation, DPNSEND_GUARANTEED | DPNSEND_NOLOOPBACK);
		else
			result = m_peer->SendTo(player_id, &description, 1, 0, NULL, NULL,
			                        DPNSEND_SYNC | DPNSEND_GUARANTEED | DPNSEND_NOLOOPBACK);
		if (FAILED(result))
		{
			if (g_network_log_enabled)
			{
				g_network_send_log << format_string("Transmission Error *%d*: [Target:%d] [Payloads:%d] [Size:%d]\n",
				                                    get_time() / 100, player_id, piece_count, compressed_size);
				g_network_send_log.flush();
			}
			ok_dialog("Debug : Transmission Error");
			return false;
		}
	}
	return true;
}

VA(0x007ab530, 0x16f)
bool t_network_peer::get_player_info(unsigned long player_id, t_network_player_info& result) const
{
	if (m_peer == NULL)
		return false;

	DWORD size = 0;

	HRESULT hresult = m_peer->GetPeerInfo(player_id, NULL, &size, 0);

	if (hresult != DPNERR_BUFFERTOOSMALL)
		return false;

	t_owned_array<char> buffer(new char[size]);
	DPN_PLAYER_INFO*    info = reinterpret_cast<DPN_PLAYER_INFO*>(buffer.get());

	memset(info, 0, size);
	info->dwSize = sizeof(DPN_PLAYER_INFO);
	hresult = m_peer->GetPeerInfo(player_id, info, &size, 0);
	if (FAILED(hresult))
		return false;
	result.is_local = (info->dwPlayerFlags & DPNPLAYER_LOCAL) != 0;
	result.is_host = (info->dwPlayerFlags & DPNPLAYER_HOST) != 0;

	WCHAR const*        wide_name = info->pwszName;
	int                 length = wcslen(wide_name) + 1;
	t_owned_array<char> name(new char[length]);

	std::copy(wide_name, wide_name + length, name.get());
	result.name = name.get();
	return true;
}

// Retail bug: an answer from a game that has started removes the first game of
// the list, not that game.
//
// Retail bug: each answer adds two references to the address of its sender, one in
// t_network_address::set and one here, and nobody gives them back.
//
// Evidence: the ids are compared with memcmp; operator== for a GUID gives other code.
VA(0x007ab6a0, 0x409)
void t_network_peer::add_host(DPNMSG_ENUM_HOSTS_RESPONSE const* message)
{
	DPN_APPLICATION_DESC const* description = message->pApplicationDescription;

	m_lock.lock();

	t_network_application_data const* data
		= static_cast<t_network_application_data const*>(description->pvApplicationReservedData);

	for (t_host_list::iterator position = m_hosts.begin(); position != m_hosts.end(); position++)
	{
		if ((data != NULL && data->is_started) || memcmp(&position->session_id, &description->guidInstance, sizeof(GUID)) == 0)
		{
			m_hosts.erase(position);
			break;
		}
	}
	m_lock.unlock();

	t_network_host_info info;
	WCHAR const*        wide_name = description->pwszSessionName;
	int                 length = wcslen(wide_name) + 1;
	t_owned_array<char> name(new char[length]);

	std::copy(wide_name, wide_name + length, name.get());
	info.session_name = name.get();
	info.ping = message->dwRoundTripLatencyMS / 2;
	info.player_count = description->dwCurrentPlayers;
	info.session_id = description->guidInstance;
	info.address.set(message->pAddressSender, true);

	IDirectPlay8Address* address = message->pAddressSender;

	if (address != NULL)
		address->AddRef();
	if (data == NULL)
	{
		info.map_difficulty = k_difficulty_novice;
		info.map_name = "Not selected";
		info.is_started = false;
		info.has_password = false;
		info.expansion = k_original_game;
	}
	else
	{
		info.map_name = std::string(data->text);
		info.map_description = std::string(data->text + strlen(data->text) + 1);
		info.map_difficulty = data->map_difficulty;
		info.is_started = data->is_started;
		info.has_password = data->has_password;
		info.expansion = data->expansion;
	}
	m_lock.lock();
	m_hosts.push_back(info);
	m_lock.unlock();
}

VA(0x007abab0, 0x31)
bool t_network_peer::set_application_description(t_network_application_description const& description) const
{
	if (m_peer == NULL)
		return false;

	HRESULT result = m_peer->SetApplicationDesc(description.get_description(), 0);

	return SUCCEEDED(result);
}

VA(0x007abaf0, 0xfe)
bool t_network_peer::enumerate_hosts(t_network_address const& address, unsigned long* operation)
{
	m_hosts.clear();

	HRESULT result = m_peer->EnumHosts(t_network_application_description(false).get_description(), address.get_address(),
	                                   address.get_address(), NULL, 0, 0, 0, 0, NULL, operation,
	                                   DPNENUMHOSTS_OKTOQUERYFORADDRESSING);

	return result == DPNSUCCESS_PENDING || result == DPN_OK;
}

// Retail bug: the name is that of the moment of joining. Nobody handles DPN_MSGID_PEER_INFO, so who
// takes another name in the setup keeps the old one in the list for kicking and in the chat menu.
VA(0x007abbf0, 0x194)
t_network_player_info t_network_peer::add_player(unsigned long player_id)
{
	t_network_player_info info;

	if (!get_player_info(player_id, info))
		return info;
	if (info.is_host)
		m_host_player_id = player_id;
	m_lock.lock();
	m_players.insert(t_player_map::value_type(player_id, info));
	m_lock.unlock();
	return info;
}

VA(0x007abdd0, 0x6d)
void t_network_peer::remove_player(unsigned long player_id)
{
	m_lock.lock();

	t_player_map::iterator position = m_players.find(player_id);

	if (position != m_players.end())
		m_players.erase(position);
	m_lock.unlock();
}

VA(0x007abe40, 0x1e)
void t_network_peer::lock(bool locked)
{
	if (locked)
		m_lock.lock();
	else
		m_lock.unlock();
}

VA(0x007abe60, 0x4)
t_network_peer::t_player_map const& t_network_peer::get_players() const
{
	return m_players;
}

VA(0x007abe70, 0xf6)
std::auto_ptr<t_network_application_description> t_network_peer::get_application_description() const
{
	if (m_peer == NULL)
		return std::auto_ptr<t_network_application_description>();

	DWORD size = 0;

	m_peer->GetApplicationDesc(NULL, &size, 0);
	if (size == 0)
		return std::auto_ptr<t_network_application_description>();

	std::auto_ptr<t_network_application_description> result(new t_network_application_description(size));

	m_peer->GetApplicationDesc(result->get_description(), &size, 0);
	return result;
}

VA(0x007abf70, 0x1b)
void t_network_peer::destroy_peer(unsigned long player_id)
{
	if (m_peer != NULL)
		m_peer->DestroyPeer(player_id, NULL, 0, 0);
}

void t_network_peer::set_host_player_id(unsigned long player_id)
{
	m_host_player_id = player_id;
}

unsigned long t_network_peer::get_host_player_id() const
{
	return m_host_player_id;
}

t_network_peer::t_host_list const& t_network_peer::get_hosts() const
{
	return m_hosts;
}
