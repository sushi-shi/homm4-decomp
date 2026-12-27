// The number that tells this version of the game from other programs in a network.
#ifndef GET_APPLICATION_GUID_H
#define GET_APPLICATION_GUID_H

#include "fixed_ints.h"

// A number of 128 bits, in the parts in which Windows writes one.
struct GUID
{
	u32   Data1;
	u16 Data2;
	u16 Data3;
	u8  Data4[8];
};

GUID const& get_application_guid();

#endif
