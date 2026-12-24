// A list of flags of any length, one byte each in a file.
#include "precompiled.h"

#include "bool_array.h"

#include "streambuf_operators.h"
#include "va.h"

VA(0x0059f110, 0xc7)
bool t_bool_array::read(std::streambuf& stream)
{
	int count = get<unsigned short>(stream);

	resize(count);
	if (count > 0)
		::read(stream, begin(), count);
	return true;
}

VA(0x0059f1e0, 0x6f)
bool t_bool_array::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, size());
	if (size() > 0)
		::write(stream, begin(), size());
	return true;
}
