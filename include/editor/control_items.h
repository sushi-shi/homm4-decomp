// What the dialogs do with their controls, under the names that the original has for it in
// mfc_control_item_insert_failure.h: items with their data, and the text of a control as a number.
#ifndef EDITOR_CONTROL_ITEMS_H
#define EDITOR_CONTROL_ITEMS_H

#include <algorithm>
#include <string>

#include "dialogs/Control.h"
#include "fixed_ints.h"

namespace editor
{
	// Adds an item with its data and returns its index.
	inline i32 insert_item(dialogs::ItemControl& box, std::string const& text, intptr_t data)
	{
		i32 index = box.add(text);

		box.setItemData(index, data);
		return index;
	}

	// The index of the first item with this data, or -1.
	inline i32 find_item(dialogs::ItemControl const& box, intptr_t data)
	{
		return box.itemWith(data);
	}

	// Selects the first item with this data, or none.
	inline void select_item(dialogs::ItemControl& box, intptr_t data)
	{
		box.select(find_item(box, data));
	}

	// The number at the beginning of a text, 0 without one. It is what atoi gives in the original: more than ten digits run
	// over, so that 4294967297 is 1.
	inline i32 get_number(std::string const& text)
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

	inline i32 get_window_int(dialogs::Control const& control)
	{
		return get_number(control.text());
	}

	// The number of the range that is nearest to the one in the control.
	inline i32 get_window_int(dialogs::Control const& control, i32 minimum, i32 maximum)
	{
		return std::clamp(get_window_int(control), minimum, maximum);
	}

	inline void set_window_int(dialogs::Control& control, i32 value)
	{
		control.setText(std::to_string(value));
	}

	// Writes the nearest number of the range into the control if its number lies outside.
	inline void limit_window_int(dialogs::Control& control, i32 minimum, i32 maximum)
	{
		i32 value = get_window_int(control);

		if (value < minimum || value > maximum)
			set_window_int(control, value < minimum ? minimum : maximum);
	}
}

#endif
