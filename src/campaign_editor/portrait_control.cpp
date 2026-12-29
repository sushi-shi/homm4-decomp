#include "stdafx.h"

#include "portrait_control.h"

#include "constructor_failure.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "resource.h"

namespace
{
	COLORREF const k_transparent_color = RGB(255, 0, 255);

	// The color of the first pixel is transparent.
	//
	// Retail bug: masked_image_dc supplies its own handle to CreateCompatibleDC before
	// it has one. The new context is therefore compatible with the screen.
	VA(0x00617010, 0x5dd)
	void draw_transparent_bitmap(CDC& dc, CBitmap* bitmap, int x, int y)
	{
		BITMAP bitmap_info;

		bitmap->GetBitmap(&bitmap_info);

		CSize size(bitmap_info.bmWidth, bitmap_info.bmHeight);
		CDC   image_dc;

		image_dc.CreateCompatibleDC(&dc);

		t_dc_selection<CBitmap> image_selection(image_dc, bitmap);
		COLORREF                transparent_color = image_dc.GetPixel(0, 0);
		CDC                     inverse_mask_dc;

		inverse_mask_dc.CreateCompatibleDC(&dc);

		CBitmap inverse_mask;

		inverse_mask.CreateBitmap(size.cx, size.cy, 1, 1, NULL);

		t_dc_selection<CBitmap> inverse_mask_selection(inverse_mask_dc, &inverse_mask);
		CDC                     mask_dc;

		mask_dc.CreateCompatibleDC(&dc);

		CBitmap mask;

		mask.CreateBitmap(size.cx, size.cy, 1, 1, NULL);

		t_dc_selection<CBitmap> mask_selection(mask_dc, &mask);
		CDC                     result_dc;

		result_dc.CreateCompatibleDC(&dc);

		CBitmap result;

		result.CreateCompatibleBitmap(&dc, size.cx, size.cy);

		t_dc_selection<CBitmap> result_selection(result_dc, &result);
		CDC                     masked_image_dc;

		masked_image_dc.CreateCompatibleDC(&masked_image_dc);

		CBitmap masked_image;

		masked_image.CreateCompatibleBitmap(&dc, size.cx, size.cy);

		t_dc_selection<CBitmap> masked_image_selection(masked_image_dc, &masked_image);

		{
			t_dc_background_color background_color(image_dc, transparent_color);

			mask_dc.BitBlt(0, 0, size.cx, size.cy, &image_dc, 0, 0, SRCCOPY);
		}
		inverse_mask_dc.BitBlt(0, 0, size.cx, size.cy, &mask_dc, 0, 0, NOTSRCCOPY);
		result_dc.BitBlt(0, 0, size.cx, size.cy, &dc, x, y, SRCCOPY);
		result_dc.BitBlt(0, 0, size.cx, size.cy, &mask_dc, 0, 0, SRCAND);
		masked_image_dc.BitBlt(0, 0, size.cx, size.cy, &image_dc, 0, 0, SRCCOPY);
		masked_image_dc.BitBlt(0, 0, size.cx, size.cy, &inverse_mask_dc, 0, 0, SRCAND);
		result_dc.BitBlt(0, 0, size.cx, size.cy, &masked_image_dc, 0, 0, SRCPAINT);
		dc.BitBlt(x, y, size.cx, size.cy, &result_dc, 0, 0, SRCCOPY);
	}
}

t_screen_point const t_portrait_control::k_portrait_size(52, 52);
t_screen_point const t_portrait_control::k_frame_size(56, 56);
t_screen_point const t_portrait_control::k_portrait_pos((k_frame_size - k_portrait_size) / 2);

BEGIN_MESSAGE_MAP(t_portrait_control, CWnd)
	ON_WM_PAINT()
	ON_WM_SYSCOLORCHANGE()
END_MESSAGE_MAP()

VA(0x00617670, 0x1db)
t_portrait_control::t_portrait_control(CWnd* parent)
{
	m_frame_instance = AfxGetResourceHandle();
	m_frame_resource = FindResource(m_frame_instance, MAKEINTRESOURCE(IDB_PORTRAIT_FRAME), RT_BITMAP);
	load_frame();
	{
		CClientDC screen_dc(NULL);

		m_picture.CreateCompatibleBitmap(&screen_dc, k_frame_size.x, k_frame_size.y);
	}
	update_picture();
	if (!Create(NULL, NULL, WS_VISIBLE, CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_portrait_control>();
}

inline CPoint t_portrait_control::get_frame_position() const
{
	CRect rect;

	GetClientRect(&rect);
	return CPoint(rect.left + (rect.Width() - k_frame_size.x) / 2, rect.top + (rect.Height() - k_frame_size.y) / 2);
}

inline void t_portrait_control::load_frame()
{
	HBITMAP handle = AfxLoadSysColorBitmap(m_frame_instance, m_frame_resource);

	m_frame.DeleteObject();
	m_frame.Attach(handle);
}

VA(0x00617a90, 0x18a)
void t_portrait_control::set_portrait(t_cached_ptr<t_bitmap_layer> portrait)
{
	if (portrait.get() == m_portrait.get())
		return;
	m_portrait = portrait;
	update_picture();
	InvalidateRect(CRect(get_frame_position() + CSize(k_portrait_pos.x, k_portrait_pos.y),
	                     CSize(k_portrait_size.x, k_portrait_size.y)),
	               FALSE);
}

VA(0x00617c20, 0x311)
void t_portrait_control::update_picture()
{
	CDC dc;
	CDC image_dc;

	{
		CClientDC screen_dc(NULL);

		dc.CreateCompatibleDC(&screen_dc);
		image_dc.CreateCompatibleDC(&screen_dc);
	}

	t_dc_selection<CBitmap> selection(dc, &m_picture);

	{
		t_dc_selection<CBitmap> frame_selection(image_dc, &m_frame);

		dc.BitBlt(0, 0, k_frame_size.x, k_frame_size.y, &image_dc, 0, 0, SRCCOPY);
	}
	if (m_portrait != NULL)
	{
		t_mfc_dib_section<unsigned short> image(k_portrait_size.x, k_portrait_size.y);

		{
			t_dc_selection<CBitmap> image_selection(image_dc, &image);
			CBrush                  brush(k_transparent_color);
			t_dc_selection<CBrush>  brush_selection(image_dc, &brush);

			image_dc.PatBlt(0, 0, k_portrait_size.x, k_portrait_size.y, PATCOPY);
		}
		m_portrait->draw_to(image);
		draw_transparent_bitmap(dc, &image, k_portrait_pos.x, k_portrait_pos.y);
	}
}

VA(0x00617f40, 0x329)
void t_portrait_control::OnPaint()
{
	CPaintDC dc(this);
	CRect    clip_box;

	dc.GetClipBox(&clip_box);

	CDC buffer_dc;

	buffer_dc.CreateCompatibleDC(&dc);

	CBitmap buffer;

	buffer.CreateCompatibleBitmap(&dc, clip_box.Width(), clip_box.Height());

	t_dc_selection<CBitmap> buffer_selection(buffer_dc, &buffer);

	{
		CBrush                 brush(GetSysColor(COLOR_BTNFACE));
		t_dc_selection<CBrush> brush_selection(buffer_dc, &brush);

		buffer_dc.PatBlt(0, 0, clip_box.Width(), clip_box.Height(), PATCOPY);
	}
	{
		t_dc_window_origin origin(buffer_dc, clip_box.left, clip_box.top);
		CDC                picture_dc;

		picture_dc.CreateCompatibleDC(&dc);

		t_dc_selection<CBitmap> picture_selection(picture_dc, &m_picture);
		CPoint                  position = get_frame_position();

		buffer_dc.BitBlt(position.x, position.y, k_frame_size.x, k_frame_size.y, &picture_dc, 0, 0, SRCCOPY);
	}
	dc.BitBlt(clip_box.left, clip_box.top, clip_box.Width(), clip_box.Height(), &buffer_dc, 0, 0, SRCCOPY);
}

VA(0x006182b0, 0x38)
void t_portrait_control::OnSysColorChange()
{
	CWnd::OnSysColorChange();
	load_frame();
	update_picture();
}
