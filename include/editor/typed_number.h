#ifndef EDITOR_TYPED_NUMBER_H
#define EDITOR_TYPED_NUMBER_H

#include <string>

#include "fixed_ints.h"

namespace editor
{
	// The number at the beginning of what the player typed, 0 without one. It is the number that atol gives in the original:
	// more than ten digits run over, so that 4294967297 is 1.
	inline i32 typed_number(std::string const& text)
	{
		u32 number = 0;

		for (char digit : text)
		{
			if (digit < '0' || digit > '9')
				break;
			number = number * 10 + u32(digit - '0');
		}
		return i32(number);
	}
}

#endif
