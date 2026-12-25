// Holds a COM object for network games. Nothing makes one, and what it was for is not known.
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
