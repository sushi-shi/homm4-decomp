// What the editor's own sources need of the bought toolkit for windows, the classes SEC*.
//
// This header is ours, not the vendor's: we have none of the toolkit's headers. The names of the
// classes, their bases and sizes and the places of the virtual functions are proven by the
// program (config/retail/editor/toolkit-classes.tsv and toolkit-virtuals.tsv). A function that
// one of MFC declares keeps MFC's name; every other name is ours and says what the code does.
#ifndef OBJECTIVE_TOOLKIT_H
#define OBJECTIVE_TOOLKIT_H

// afxpriv.h reads afxconv.h for conversions of text, and that one a header of ATL which our
// compiler's tree does not have. Nothing here converts text, so it is left out.
#define __AFXCONV_H__
#include <afxpriv.h>

class SECControlBarInfo;

// Styles of a control bar beyond those of MFC.
enum t_sec_bar_style
{
	k_sec_bar_resizable = 0x4,
	k_sec_bar_border_space = 0x10,
	k_sec_bar_own_borders = 0x100,
	k_sec_bar_gripper = 0x200,
	k_sec_bar_close_button = 0x400,
	k_sec_bar_expand_button = 0x800
};

// The text of the status line while a bar is dragged, in the toolkit's resources.
enum
{
	k_sec_drag_help_id = 0x5037
};

// The sizes and colors of the system that the toolkit's windows share, 0x44 bytes at 0x0085a508.
struct SECSystemData
{
	int border_width;
	int border_height;
	COLORREF face;
	COLORREF shadow;
	COLORREF highlight;
	COLORREF window_frame;
	COLORREF light;
	COLORREF dark_shadow;
	COLORREF window_text;
	COLORREF window;
	COLORREF selection;
	COLORREF selected_text;
	HCURSOR arrow_cursor;
	HCURSOR cursors[3];
	BOOL is_windows_4;

	SECSystemData();
	~SECSystemData();
};

extern SECSystemData g_sec_system_data;

// The strip by which a docked bar is dragged: two lines side by side with space around them.
class SECGripperInfo : public CObject
{
public:
	SECGripperInfo();
	virtual ~SECGripperInfo();

	virtual int get_horizontal_size() const;
	virtual int get_vertical_size() const;

	int m_horizontal_spaces[5];
	int m_vertical_spaces[5];
	int m_border;
	CString m_close_text;
	CString m_expand_text;
	CString m_contract_text;
};

class SECControlBar : public CControlBar
{
	DECLARE_DYNAMIC(SECControlBar)

public:
	SECControlBar();
	virtual ~SECControlBar();

	// The compiler gives functions of one name their places in the reverse order.
	virtual BOOL Create(char const* class_name, char const* window_name, UINT id, DWORD style,
	                    DWORD extended_style, RECT const& rect, CWnd* parent,
	                    CCreateContext* context);
	virtual BOOL Create(CWnd* parent, char const* window_name, DWORD style, DWORD extended_style,
	                    UINT id, CCreateContext* context);

protected:
	virtual void calc_client_rect(CRect& rect);
	virtual CDockContext* create_dock_context();
	virtual void set_extended_style(DWORD style, BOOL redraw);
	virtual void modify_extended_style(DWORD removed, DWORD added, BOOL redraw);
	virtual void draw_borders(CDC* dc, CRect& rect);
	virtual void get_info(SECControlBarInfo* info);
	virtual void calc_inside_rect(CRect& rect, BOOL horizontal, BOOL for_gripper);

	// The frame calls the first and the third of each group around the change.
	virtual void before_docking()
	{
		on_before_docking();
	}
	virtual void on_before_docking();
	virtual void on_docked()
	{
	}
	virtual void before_floating()
	{
		on_before_floating();
	}
	virtual void on_before_floating();
	virtual void on_floated()
	{
	}
	virtual void before_floating_among_frames()
	{
		on_before_floating_among_frames();
	}
	virtual void on_before_floating_among_frames();
	virtual void on_floated_among_frames()
	{
	}

	virtual void get_extra_info(SECControlBarInfo* info);
	virtual void on_size_changed(int width, int height);
	virtual void set_extra_info(SECControlBarInfo* info);
	virtual BOOL has_expand_button()
	{
		return TRUE;
	}
	virtual BOOL has_close_button()
	{
		return TRUE;
	}
	virtual void add_gripper(CRect& rect, BOOL horizontal);
	virtual void draw_gripper(CDC* dc, CRect& rect);
	virtual void place_close_button(CDC* dc, CRect& rect, BOOL horizontal);
	virtual void draw_pressed_close_button(CDC* dc);
	virtual void draw_close_button(CDC* dc);
	virtual void place_expand_button(CDC* dc, CRect& rect, BOOL horizontal);
	virtual void draw_pressed_expand_button(CDC* dc);
	virtual void draw_expand_button(CDC* dc);
	virtual void update_expand_button(BOOL horizontal);

	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

public:
	CSize m_horizontal_size;
	CSize m_last_size;
	CSize m_vertical_size;
	CSize m_floating_size;
	int m_column;
	float m_width_share;
	float m_height_share;
	DWORD m_extended_style;
	CRect m_border_space;
	void* m_manager;
	SECGripperInfo m_gripper;
	CRect m_close_button_rect;
	int m_close_button_state;
	CRect m_expand_button_rect;
	int m_expand_button_state;
	BOOL m_can_expand;
	BOOL m_can_contract;
	BOOL m_is_horizontal;
	int m_unknown_12c;
	int m_unknown_130;
};

// Drags a control bar.
class SECDockContext : public CDockContext
{
public:
	SECDockContext(CControlBar* bar);
	~SECDockContext();

	virtual void StartDrag(CPoint point);
	virtual void StartResize(int hit_test, CPoint point);
	virtual void ToggleDocking();
	virtual void toggle_docking_of_docked_bar();

	void Move(CPoint point);
	void EndDrag();
	void Stretch(CPoint point);
	void EndResize();
	void CancelLoop();
	DWORD CanDock();

	CRect m_last_rect;
	CPoint m_start_point;
	CSize m_unknown_c8;
	int m_last_index;
	int m_unknown_d4;
	int m_sizes[4];
};

// Of the two frames only the functions up to the last one that a source calls are declared.
class SECFrameWnd : public CFrameWnd
{
	DECLARE_DYNCREATE(SECFrameWnd)

public:
	virtual CDockBar* create_dock_bar();
	virtual void FloatControlBar(CControlBar* bar, CPoint point, DWORD style = CBRS_ALIGN_TOP);
};

class SECMDIFrameWnd : public CMDIFrameWnd
{
	DECLARE_DYNCREATE(SECMDIFrameWnd)

public:
	struct t_dock_share
	{
		float share;
		int length;
		int index;
	};

	virtual CDockBar* create_dock_bar();
	virtual void dock_control_bar(CControlBar* bar, UINT dock_bar_id, int top, int left,
	                              float share, int length);
	virtual void dock_control_bar(CControlBar* bar, RECT const* rect, UINT dock_bar_id,
	                              t_dock_share const* share);
	virtual void FloatControlBar(CControlBar* bar, CPoint point, DWORD style = CBRS_ALIGN_TOP);
};

#endif
