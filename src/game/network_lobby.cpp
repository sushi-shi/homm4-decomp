#include "precompiled.h"

#include "network_lobby.h"

#include <windows.h>
#include <unknwn.h>

VA(0x007a7540, 0x17)
t_network_lobby::~t_network_lobby()
{
	if (m_application != NULL)
	{
		m_application->Release();
		m_application = NULL;
	}
}
