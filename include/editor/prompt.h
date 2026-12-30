// Questions for one line of text or one number. False if the player cancelled, and the value is as before.
#ifndef EDITOR_PROMPT_H
#define EDITOR_PROMPT_H

#include <string>

#include "fixed_ints.h"

namespace editor
{
	bool enter_text(std::string& text, std::string const& title, std::string const& prompt, bool can_be_empty);
	// A number out of the range is refused with a message.
	bool enter_number(i32& value, std::string const& title, std::string const& prompt, i32 minimum, i32 maximum);
}

#endif
