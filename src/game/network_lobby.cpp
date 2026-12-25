#include "precompiled.h"

#include "network_lobby.h"

#include <windows.h>
#include <unknwn.h>

t_network_lobby::~t_network_lobby()
{
	if (m_application != 0)
	{
		m_application->Release();
		m_application = 0;
	}
}
