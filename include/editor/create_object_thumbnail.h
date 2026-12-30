#ifndef EDITOR_CREATE_OBJECT_THUMBNAIL_H
#define EDITOR_CREATE_OBJECT_THUMBNAIL_H

#include <memory>

#include "abstract_bitmap.h"
#include "screen_point.h"

class t_editor_adv_object;

namespace editor
{
	// The colors of the lists of objects, five bits each of red, green and blue.
	inline constexpr u16 k_window_color = 0x7fff;
	inline constexpr u16 k_highlight_color = 0x379f;

	// The object in the middle of a picture of this size, on the color of a window or of a selection.
	std::unique_ptr<t_abstract_bitmap<u16>> create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
	                                                               t_screen_point const& size);
}

#endif
