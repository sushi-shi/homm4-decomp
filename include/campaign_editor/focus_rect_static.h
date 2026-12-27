#ifndef FOCUS_RECT_STATIC_H
#define FOCUS_RECT_STATIC_H

// A static control that can draw a focus rectangle round itself: a dialog shows with it which of
// its buttons has the keyboard.
//
// Evidence: the class's name stands in the editor's type information. The names of the file and
// of the members are ours.
class t_focus_rect_static : public CStatic
{
public:
	t_focus_rect_static() : m_show_focus_rect(false)
	{
	}

	void show_focus_rect(bool show);

protected:
	//{{AFX_MSG(t_focus_rect_static)
	afx_msg void OnPaint();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	bool m_show_focus_rect;
};

#endif
