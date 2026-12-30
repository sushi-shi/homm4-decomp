#include "precompiled.h"

#include "create_object_thumbnail.h"

#include "editor_adv_object.h"
#include "screen_rect.h"

// An object that is larger than the thumbnail is drawn whole and then made smaller.
std::unique_ptr<t_abstract_bitmap<u16>> editor::create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
                                                                       t_screen_point const& size)
{
	t_screen_rect  rect = object.get_rect();
	t_screen_point object_size = rect.size();
	t_screen_point image_size;

	if (size.x >= object_size.x && size.y >= object_size.y)
		image_size = size;
	else if (object_size.x > object_size.y)
		image_size = t_screen_point(object_size.x, size.y * object_size.x / size.x);
	else
		image_size = t_screen_point(size.x * object_size.y / size.y, object_size.y);

	t_memory_bitmap<u16> image(image_size.x, image_size.y);

	fill(image, image.get_rect(), is_selected ? k_highlight_color : k_window_color);

	t_screen_point point((image_size.x - object_size.x) / 2, (image_size.y - object_size.y) / 2);

	point -= rect.top_left();
	object.draw_shadow_to(0, image, point);
	object.draw_to(0, image, point);

	auto thumbnail = std::make_unique<t_memory_bitmap<u16>>(size.x, size.y);

	for (i32 y = 0; y < size.y; ++y)
	{
		u16*       dest = thumbnail->advance_line(thumbnail->get_data_ptr(), y);
		u16 const* source = image.advance_line(image.get_data_ptr(), (2 * y + 1) * image_size.y / (2 * size.y));

		for (i32 x = 0; x < size.x; ++x)
			dest[x] = source[(2 * x + 1) * image_size.x / (2 * size.x)];
	}
	return thumbnail;
}
