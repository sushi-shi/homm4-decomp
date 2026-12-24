// The connection to a program that arranges network games.
//
// Evidence: only the destructor is left (0x007a7540), and the network manager has a pointer that is never set. The object stands
// between network_event_playback and network_manager; the name is ours.
#ifndef NETWORK_LOBBY_H
#define NETWORK_LOBBY_H

struct IUnknown;

class t_network_lobby
{
public:
	~t_network_lobby();

private:
	IUnknown* m_application;
};

#endif
