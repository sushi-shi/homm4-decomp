// A control bar of the toolkit whose client area always has the size it was made with, docked or
// floating. The small window of the map and a frame around another window derive from it.
//
// Evidence: the names of the classes are in the type information. The functions that replace
// those of MFC and of the toolkit have their names, all other names are ours.
#ifndef FIXED_SIZE_CONTROL_BAR_H
#define FIXED_SIZE_CONTROL_BAR_H

#include "objective_toolkit.h"

class t_fixed_size_control_bar : public SECControlBar
{
public:
	struct t_creation_info
	{
		char const* class_name;
		char const* window_name;
		UINT id;
		DWORD style;
		DWORD extended_style;
		CSize size;
		CWnd* parent;
	};

	explicit t_fixed_size_control_bar(t_creation_info const& info);

	virtual CSize CalcDynamicLayout(int length, DWORD mode);

protected:
	t_fixed_size_control_bar();

	bool create(char const* class_name, char const* window_name, UINT id, DWORD style,
	            DWORD extended_style, CSize const& size, CWnd* parent);

	virtual void GetInsideRect(CRect& rect) const;
	virtual SECDockContext* NewDockContext();
	virtual void DrawBorders(CDC* dc, CRect& rect);

	afx_msg void OnWindowPosChanging(WINDOWPOS* position);
	DECLARE_MESSAGE_MAP()

private:
	CSize m_size;
}; // SIZE(t_fixed_size_control_bar, 0x13c)

#endif
