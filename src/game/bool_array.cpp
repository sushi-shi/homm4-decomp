#include "precompiled.h"

#include "bool_array.h"

#include "streambuf_operators.h"

bool t_bool_array::read(std::streambuf& stream)
{
	i32 count = get<u16>(stream);

	resize(count);
	if (count > 0)
		::read(stream, begin(), count);
	return true;
}

bool t_bool_array::write(std::streambuf& stream) const
{
	put<u16>(stream, size());
	if (size() > 0)
		::write(stream, begin(), size());
	return true;
}
