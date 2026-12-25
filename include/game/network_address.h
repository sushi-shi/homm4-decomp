// The address of a computer of a network game.
//
// Evidence: the type information of the exception that the constructor throws names the class. The
// names of its members are ours.
#ifndef NETWORK_ADDRESS_H
#define NETWORK_ADDRESS_H

#include <string>

struct IDirectPlay8Address;

enum t_network_protocol
{
	k_network_protocol_ipx,
	k_network_protocol_tcp_ip
};

class t_network_address
{
public:
	t_network_address();
	t_network_address(t_network_address const& other); // the copy does not own the address
	t_network_address(t_network_protocol protocol);
	~t_network_address();

	IDirectPlay8Address*  get_address() const;
	IDirectPlay8Address** get_address_list() const; // an array that holds only this address
	void                  set(IDirectPlay8Address* address, bool adds_reference);
	bool                  set_port(int port);
	bool                  set_host_name(std::string const& name);

private:
	void release();

	IDirectPlay8Address* m_address;
	bool                 m_is_owner;
}; // SIZE(t_network_address, 0x8)

#endif
