#include "stdafx.h"

#include "create_object_thumbnail.h"

#include "editor_adv_object.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "owned_ptr.h"
#include "screen_rect.h"

// An object that is larger than the thumbnail is drawn whole and then made smaller.
//
// The object stands in the middle of a picture that has the proportions of the thumbnail. The
// larger side of the object gives that picture its size:
//
//   +-------------+
//   |             |                       +-------+
//   |#############|                       |       |
//   |## object ###|  --- StretchBlt --->  |#######|
//   |#############|                       |       |
//   |             |                       +-------+
//   +-------------+
//
// Evidence: the two sizes as points give the CBitmap cleanup at 0x6ed45f. Computing both
// offsets in the point constructor is chosen, not proven. A separate local for y also fits.
VA(0x00499f90, 0x535)
std::auto_ptr<t_abstract_bitmap<unsigned short> > create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
                                                                          t_screen_point const& size)
{
	CClientDC      screen_dc(NULL);
	t_screen_rect  rect = object.get_rect();
	t_screen_point object_size = rect.size();
	t_screen_point image_size;

	if (size.x >= object_size.x && size.y >= object_size.y)
		image_size = size;
	else if (object_size.x > object_size.y)
		image_size = t_screen_point(object_size.x, size.y * object_size.x / size.x);
	else
		image_size = t_screen_point(size.x * object_size.y / size.y, object_size.y);

	t_owned_ptr<t_mfc_dib_section<unsigned short> > thumbnail;

	{
		t_mfc_dib_section<unsigned short> image(image_size.x, image_size.y);
		CDC                               image_dc;

		image_dc.CreateCompatibleDC(&screen_dc);

		t_dc_selection<CBitmap> image_selection(image_dc, &image);

		{
			CBrush                 brush(GetSysColor(is_selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
			t_dc_selection<CBrush> brush_selection(image_dc, &brush);

			image_dc.PatBlt(0, 0, image_size.x, image_size.y, PATCOPY);
		}

		t_screen_point point((image_size.x - object_size.x) / 2, (image_size.y - object_size.y) / 2);

		point -= rect.top_left();
		object.draw_shadow_to(0, image, point);
		object.draw_to(0, image, point);
		thumbnail.reset(new t_mfc_dib_section<unsigned short>(size.x, size.y));

		CDC thumbnail_dc;

		thumbnail_dc.CreateCompatibleDC(&screen_dc);

		t_dc_selection<CBitmap> thumbnail_selection(thumbnail_dc, thumbnail.get());
		t_dc_stretch_mode       stretch_mode(thumbnail_dc, COLORONCOLOR);

		thumbnail_dc.StretchBlt(0, 0, size.x, size.y, &image_dc, 0, 0, image_size.x, image_size.y, SRCCOPY);
	}

	std::auto_ptr<t_abstract_bitmap<unsigned short> > result(new t_memory_bitmap<unsigned short>(size.x, size.y));

	thumbnail->draw_to(*result);
	return result;
}
