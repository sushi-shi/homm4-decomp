// The picture of a hero in a frame, as a control of a dialog.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef PORTRAIT_CONTROL_H
#define PORTRAIT_CONTROL_H

#include "bitmap_layer.h"
#include "cached_ptr.h"

class t_portrait_control : public CWnd
{
public:
	static t_screen_point const k_portrait_size;

	t_portrait_control(CWnd* parent);

	void set_portrait(t_cached_ptr<t_bitmap_layer> portrait);

protected:
	afx_msg void OnPaint();
	afx_msg void OnSysColorChange();
	DECLARE_MESSAGE_MAP()

private:
	static t_screen_point const k_frame_size;
	static t_screen_point const k_portrait_offset; // in the frame

	CPoint get_frame_position() const; // in the middle of the window
	void   load_frame();
	void   update_picture();

	HINSTANCE                    m_frame_instance;
	HRSRC                        m_frame_resource;
	CBitmap                      m_frame; // in the colors of the system
	CBitmap                      m_picture; // the portrait in its frame
	t_cached_ptr<t_bitmap_layer> m_portrait;
}; // SIZE(t_portrait_control, 0x5c)

#endif
