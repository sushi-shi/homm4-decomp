// The number that tells this version of the game from other programs in a network.
#ifndef GET_APPLICATION_GUID_H
#define GET_APPLICATION_GUID_H

// A number of 128 bits, in the parts in which Windows writes one.
struct GUID
{
	unsigned int   Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char  Data4[8];
};

GUID const& get_application_guid();

#endif
