#include "precompiled.h"

#include "network_address.h"

#include <dplay8.h>
#include <string.h>

#include "constructor_failure.h"
#include "owned_array.h"
#include "va.h"

VA(0x007a4f90, 0xd)
t_network_address::t_network_address()
{
	m_address = 0;
	m_is_owner = false;
}

VA(0x007a4fa0, 0x11)
t_network_address::t_network_address(t_network_address const& other)
{
	m_address = other.m_address;
	m_is_owner = false;
}

VA(0x007a4fc0, 0x88)
t_network_address::t_network_address(t_network_protocol protocol)
{
	HRESULT result = CoCreateInstance(CLSID_DirectPlay8Address, 0, CLSCTX_INPROC_SERVER, IID_IDirectPlay8Address,
	                                  reinterpret_cast<void**>(&m_address));

	if (FAILED(result))
		throw t_constructor_failure<t_network_address>();
	m_is_owner = true;
	switch (protocol)
	{
	case k_network_protocol_ipx:
		result = m_address->SetSP(&CLSID_DP8SP_IPX);
		break;

	case k_network_protocol_tcp_ip:
		result = m_address->SetSP(&CLSID_DP8SP_TCPIP);
		break;

	default:
		return;
	}
	if (FAILED(result))
		throw t_constructor_failure<t_network_address>();
}

VA(0x007a51b0, 0x1e)
t_network_address::~t_network_address()
{
	release();
}

void t_network_address::release()
{
	if (m_address != 0 && m_is_owner)
	{
		m_address->Release();
		m_address = 0;
	}
}

// Retail bug: m_is_owner stays as it was. So the reference that is added to a found
// host's address is never given back, and an address in place of one that was made here
// would be released without one.
VA(0x007a51d0, 0x38)
void t_network_address::set(IDirectPlay8Address* address, bool adds_reference)
{
	release();
	m_address = address;
	if (adds_reference && address != 0)
		address->AddRef();
}

VA(0x007a5210, 0x2a)
bool t_network_address::set_port(int port)
{
	DWORD value = port;

	return SUCCEEDED(m_address->AddComponent(DPNA_KEY_PORT, &value, sizeof(value), DPNA_DATATYPE_DWORD));
}

VA(0x007a5240, 0xbb)
bool t_network_address::set_host_name(std::string const& name)
{
	int                  length = strlen(name.c_str());
	t_owned_array<WCHAR> buffer(new WCHAR[length + 1]);

	if (MultiByteToWideChar(CP_ACP, 0, name.c_str(), -1, buffer.get(), length + 1) == 0)
		return false;
	return SUCCEEDED(m_address->AddComponent(DPNA_KEY_HOSTNAME, buffer.get(), (length + 1) * sizeof(WCHAR), DPNA_DATATYPE_STRING));
}

IDirectPlay8Address* t_network_address::get_address() const
{
	return m_address;
}

VA(0x007a5300, 0x3)
IDirectPlay8Address** t_network_address::get_address_list() const
{
	return const_cast<IDirectPlay8Address**>(&m_address);
}
