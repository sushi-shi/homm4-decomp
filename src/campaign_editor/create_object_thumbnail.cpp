#include "stdafx.h"

#include "create_object_thumbnail.h"

#include "editor_adv_object.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "owned_ptr.h"
#include "screen_rect.h"

// An object that is larger than the thumbnail is drawn whole and then made smaller.
//
// Evidence: the function calls the constructors of CBitmap and of t_abstract_bitmap and that of the
// rectangle at the end, of which ours has copies, and has a copy of the destructor of the brush,
// which ours calls. Between the two pictures the original spends about 100 more of the inliner's
// budget than ours. With destructors of t_dc_selection and t_dc_stretch_mode that cost 41 instead
// of 34 all six are right, and only the order in which point is computed differs (98.5). But
// portrait_control is exact with the cheap ones. See docs/todos/leads.md.
VA(0x00499f90, 0x535)
std::auto_ptr<t_abstract_bitmap<unsigned short> > create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
                                                                          t_screen_point const& size)
{
	CClientDC     screen_dc(NULL);
	t_screen_rect rect = object.get_rect();
	int           height = rect.height();
	int           width = rect.width();
	int           image_width = size.x;
	int           image_height = height;

	if (image_width >= width && size.y >= height)
		image_height = size.y;
	else if (width > height)
	{
		image_height = size.y * width / image_width;
		image_width = width;
	}
	else
		image_width = image_width * height / size.y;

	t_owned_ptr<t_mfc_dib_section<unsigned short> > thumbnail;

	{
		t_mfc_dib_section<unsigned short> image(image_width, image_height);
		CDC                               image_dc;

		image_dc.CreateCompatibleDC(&screen_dc);

		t_dc_selection<CBitmap> image_selection(image_dc, &image);

		{
			CBrush                 brush(GetSysColor(is_selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
			t_dc_selection<CBrush> brush_selection(image_dc, &brush);

			image_dc.PatBlt(0, 0, image_width, image_height, PATCOPY);
		}

		t_screen_point point((image_width - width) / 2 - rect.left, (image_height - height) / 2 - rect.top);

		object.draw_shadow_to(0, image, point);
		object.draw_to(0, image, point);
		thumbnail.reset(new t_mfc_dib_section<unsigned short>(size.x, size.y));

		CDC thumbnail_dc;

		thumbnail_dc.CreateCompatibleDC(&screen_dc);

		t_dc_selection<CBitmap> thumbnail_selection(thumbnail_dc, thumbnail.get());
		t_dc_stretch_mode       stretch_mode(thumbnail_dc, COLORONCOLOR);

		thumbnail_dc.StretchBlt(0, 0, size.x, size.y, &image_dc, 0, 0, image_width, image_height, SRCCOPY);
	}

	std::auto_ptr<t_abstract_bitmap<unsigned short> > result(new t_memory_bitmap<unsigned short>(size.x, size.y));

	draw(*result, t_screen_point(0, 0), *thumbnail, thumbnail->get_rect());
	return result;
}
