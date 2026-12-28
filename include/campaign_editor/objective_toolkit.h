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
	k_sec_bar_fixed_size = 0x4,
	k_sec_bar_in_fixed_row = 0x8,
	k_sec_bar_border_space = 0x10,
	k_sec_bar_maximized = 0x80,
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

// Whether the frame shows a tab for each window inside.
extern BOOL g_sec_shows_tabs;

// Whether bars that a dock bar moves are not redrawn at once.
extern BOOL g_sec_moves_without_redraw;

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

// A tool bar whose buttons the user can change. Only what a source needs is declared.
class SECCustomToolBar : public SECControlBar
{
	DECLARE_DYNCREATE(SECCustomToolBar)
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

// The border of a frame window to which control bars dock. The bars stand in rows; m_arrBars holds
// a zero between two rows. Splitters between the rows and between the bars of a row change their
// sizes with the mouse.
class SECDockBar : public CDockBar
{
	DECLARE_DYNCREATE(SECDockBar)

public:
	class Splitter;

	// Where a bar goes: its place in the row, the row, and whether the row is a new one.
	struct t_place
	{
		int column;
		int row;
		int is_new_row;
	};

	SECDockBar(BOOL is_floating = FALSE, BOOL unknown = FALSE);
	virtual ~SECDockBar();

	virtual BOOL PreTranslateMessage(MSG* message);
	virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);
	virtual void DoPaint(CDC* dc);
	virtual int GetDockedVisibleCount() const;

	virtual BOOL is_expanded(CControlBar* bar);
	virtual BOOL is_alone_in_row(CControlBar* bar);
	virtual void dock_bar_at_place(CControlBar* bar, t_place const* place);
	virtual void dock_bar_at(CControlBar* bar, int row, int column);
	virtual BOOL get_row(CPtrList& bars, CControlBar* bar);
	virtual void expand_bar(CControlBar* bar, WORD expand);
	virtual void set_changed_bar(CControlBar* bar);
	virtual void redraw_edges();
	virtual void drag_splitter(Splitter* splitter, int x, int y);
	virtual void add_splitter(BOOL is_in_row, BOOL is_horizontal, int left, int top, int right,
	                          int bottom, int index);
	virtual void set_splitter_range(Splitter* splitter);
	virtual void add_client_edge(BOOL is_horizontal, int left, int top, int right, int bottom);
	virtual void redraw_row(CControlBar* bar);
	virtual void set_shares(int first, CControlBar* changed_bar, int* resizable_count,
	                        int* fixed_count);
	virtual void set_smallest_share();
	virtual float add_share(float share, CControlBar* bar);
	virtual int insert_bar_at_point(CControlBar* bar, CRect rect, CPoint point);
	virtual int insert_bar_at_place(CControlBar* bar, t_place const* place);
	virtual int insert_bar_at(CControlBar* bar, int row, int column);
	virtual int insert_bar_in_first_row(CControlBar* bar);
	virtual int insert_bar(int index, CControlBar* bar);
	virtual void get_drag_rect(CDockContext* context, CControlBar* bar, RECT const* rect, int x,
	                           int y, int* index, CRect* drag_rect, CPoint* start);
	virtual void dock_bar(CControlBar* bar, RECT const* rect);
	virtual BOOL remove_bar(CControlBar* bar, int excluded_index, BOOL add_place_holder);
	virtual void move_splitter(Splitter* splitter, int distance);

	void begin_splitters();
	void end_splitters();
	void begin_client_edges();
	void end_client_edges();
	CControlBar* get_next_visible_bar(int index);
	void redraw_rows_from(int index);

	CPtrArray m_moved_bars;
	CObArray m_client_edges;
	CObArray m_splitters;
	BOOL m_unknown_e0;
	int m_unknown_e4;
	int m_unknown_e8;
	CControlBar* m_changed_bar;
	BOOL m_is_redrawing_edges;
	BOOL m_unknown_f4;
	float m_smallest_share;
	void* m_unknown_fc[7];

	// The width and height of a splitter, and the space around a row without one.
	static int const s_splitter_width;
	static int const s_splitter_height;
	static int const s_edge_width;
	static int const s_edge_height;
}; // SIZE(SECDockBar, 0x118)

// Moves a window by DeferWindowPos, or at once if there is no list.
void AFXAPI sec_reposition_window(AFX_SIZEPARENTPARAMS* layout, HWND window, RECT const* rect,
                                  UINT flags);

// The small frame of a floating control bar.
class SECMiniDockFrameWnd : public CMiniDockFrameWnd
{
	DECLARE_DYNCREATE(SECMiniDockFrameWnd)

public:
	SECMiniDockFrameWnd();

	virtual BOOL Create(CWnd* parent, DWORD bar_style);
	virtual void RecalcLayout(BOOL notify = TRUE);
	virtual void move_and_recalc_layout(int x, int y, BOOL notify);

	SECDockBar m_sec_dock_bar;

protected:
	afx_msg void OnClose();
	afx_msg void OnNcLButtonDown(UINT hit_test, CPoint point);
	afx_msg void OnNcLButtonDblClk(UINT hit_test, CPoint point);
	DECLARE_MESSAGE_MAP()
}; // SIZE(SECMiniDockFrameWnd, 0x288)

// Of the frames only the functions up to the last one that a source calls are declared.
class SECFrameWnd : public CFrameWnd
{
	DECLARE_DYNCREATE(SECFrameWnd)

public:
	virtual CDockBar* create_dock_bar();
	virtual void FloatControlBar(CControlBar* bar, CPoint point, DWORD style = CBRS_ALIGN_TOP);
};

class SECMenuBar;
class SECStatusBar;
class SECToolBarManager;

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

	SECMDIFrameWnd();
	virtual ~SECMDIFrameWnd();

	virtual CDockBar* create_dock_bar();
	virtual void dock_control_bar(CControlBar* bar, UINT dock_bar_id, int top, int left,
	                              float share, int length);
	virtual void dock_control_bar(CControlBar* bar, RECT const* rect, UINT dock_bar_id,
	                              t_dock_share const* share);
	virtual void FloatControlBar(CControlBar* bar, CPoint point, DWORD style = CBRS_ALIGN_TOP);

	CRect m_unknown_c0;
	CRuntimeClass* m_dock_bar_class;
	CRuntimeClass* m_child_frame_class;
	CPoint m_next_child_position;
	CFrameWnd* m_active_docked_frame;
	void* m_tool_bar_manager;
	BOOL m_is_activating;
	int m_unknown_ec[3];
	void* m_unknown_f8;
	int m_unknown_fc[5];
	void* m_unknown_110;
	int m_unknown_114;
	SECMenuBar* m_menu_bar;
	void* m_unknown_11c;
	BOOL m_unknown_120;
	BOOL m_unknown_124;
	HMENU m_menu;
	int m_unknown_12c[7];
	UINT m_default_menu_id;
	UINT m_menu_id;
	CPtrList m_unknown_150;
	void* m_unknown_16c;
	int m_unknown_170;
	int m_unknown_174[5];
	int m_unknown_188;
}; // SIZE(SECMDIFrameWnd, 0x18c)

class SECMDIChildWnd : public CMDIChildWnd
{
	DECLARE_DYNCREATE(SECMDIChildWnd)

public:
	SECMDIChildWnd();
	virtual ~SECMDIChildWnd();

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);

	int m_unknown_c4[2];
	HMENU m_menu;
	void* m_unknown_d0;
	int m_unknown_d4[5];

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
}; // SIZE(SECMDIChildWnd, 0xe8)

class SECWorkbookClient;

// A frame that shows a tab for each of the windows inside.
class SECWorkbook : public SECMDIFrameWnd
{
	DECLARE_DYNCREATE(SECWorkbook)

public:
	SECWorkbook();
	virtual ~SECWorkbook();

	CObArray m_sheets;
	BOOL m_shows_tabs;
	BOOL m_shows_icons;
	CFont m_font;
	int m_unknown_1b0;
	SECWorkbookClient* m_client;
	CPen m_pens[4];
	int m_tab_width;
	int m_tab_height;
	int m_unknown_1e0;
	int m_unknown_1e4;
	int m_unknown_1e8;
	int m_unknown_1ec;
	CRect m_client_rect;
	int m_unknown_200;
	int m_unknown_204;
	CToolTipCtrl* m_tool_tip;
}; // SIZE(SECWorkbook, 0x20c)

// A window with a tab in a SECWorkbook.
class SECWorksheet : public SECMDIChildWnd
{
	DECLARE_DYNCREATE(SECWorksheet)

public:
	SECWorksheet();
	virtual ~SECWorksheet();

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);

	HICON m_icon;
	int m_index;
	BOOL m_unknown_f0;
}; // SIZE(SECWorksheet, 0xf4)

// A list box whose items the user can edit in place, with a title above it that has buttons for a
// new item, for deleting and for moving one. The dialog's own list box is replaced by it.
class SECListBoxEditor : public CWnd
{
public:
	SECListBoxEditor();
	virtual ~SECListBoxEditor();

	// Takes the place of the parent's list box with this number. The compiler gives the two their
	// places in the reverse order.
	virtual BOOL attach(CWnd* parent, UINT id, DWORD flags);
	virtual BOOL attach(UINT id, CWnd* parent, DWORD flags);

	virtual void set_unknown_148(int value);
	virtual void end_edit();
	virtual void on_begin_edit();
	virtual void on_end_edit();
	virtual void on_renamed(int index, CString old_text, CString text);
	virtual void on_added(int index, CString text);
	virtual void on_moved(int old_index, int index, CString text, DWORD data);
	virtual BOOL on_removing(int index, CString text); // FALSE to keep the item
	virtual BOOL add_item();
	virtual BOOL remove_selected_item();
	virtual BOOL move_down();
	virtual BOOL move_up();
	virtual BOOL open_item(char key);
	virtual int get_title_height();
	virtual void place_buttons();
	virtual void update_tool_tips();
	virtual void layout();
	virtual void set_flags(DWORD flags);
	virtual BOOL begin_edit(int index, char const* text, BOOL is_new);
	virtual void exchange_with_previous(int index);
	virtual BOOL remove_item(int index);
	virtual void set_unknown_14c(int value);
	virtual void unknown_70();

	CListBox* get_listbox() const;

	CButton m_browse_button;
	CToolTipCtrl m_tool_tip;
	CEdit* m_edit;
	CListBox* m_listbox;
	CRect m_button_rects[4];
	BOOL m_has_buttons[4];
	DWORD m_flags;
	BOOL m_is_attached;
	int m_title_height;
	BOOL m_is_new;
	CString m_old_text;
	BOOL m_is_cancelled;
	int m_moved_from;
	int m_moved_to;
	int m_unknown_148;
	int m_unknown_14c;
}; // SIZE(SECListBoxEditor, 0x150)

// One bar of a SECShortcutBar: a button with its name, and the window that it opens. Only what a
// source needs is declared.
class SECBar : public CObject
{
public:
	void set_font(CFont* font);
};

// A pile of bars, one of which is open.
class SECShortcutBar : public CWnd
{
	DECLARE_DYNCREATE(SECShortcutBar)

public:
	SECShortcutBar();
	virtual ~SECShortcutBar();

	virtual BOOL Create(char const* class_name, char const* window_name, DWORD style, RECT const& rect,
	                    CWnd* parent, UINT id, CCreateContext* context = NULL);
	virtual BOOL Create(CWnd* parent, DWORD style, UINT id = -1);

	virtual SECBar* add_list(char const* name, BOOL redraw = TRUE);
	// Here and below: the compiler gives functions of one name their places in the reverse order.
	virtual SECBar* add_window(CWnd* window, char const* name, BOOL redraw = TRUE);
	virtual CWnd* add_window(CRuntimeClass* window_class, char const* name, CCreateContext* context = NULL,
	                         BOOL redraw = TRUE, UINT id = -1);
	virtual SECBar* insert_list(int index, char const* name, BOOL redraw = TRUE);
	virtual SECBar* insert_window(int index, CWnd* window, char const* name, BOOL redraw = TRUE);
	virtual CWnd* insert_window(int index, CRuntimeClass* window_class, char const* name,
	                            CCreateContext* context = NULL, BOOL redraw = TRUE, UINT id = -1);
	virtual void remove_bar(int index);
	virtual void rename_bar(int index, char const* name);
	virtual void select_bar(int index);
	virtual BOOL layout();
	virtual void hide_bar(int index);
	virtual void show_bar(int index);
	virtual void on_style_changed(DWORD removed, DWORD added);

protected:
	// Whether the bar may be opened, removed, hidden and shown, and whether the window or the bar
	// may be added.
	virtual BOOL can_select_bar(int index);
	virtual BOOL can_remove_bar(int index);
	virtual BOOL can_hide_bar(int index);
	virtual BOOL can_show_bar(int index);
	virtual BOOL can_add_window(CWnd* window);
	virtual BOOL can_add_bar(SECBar* bar);

	virtual void create_resources();
	virtual void delete_resources();
	virtual void set_sizes(int size, int button_size);
	virtual void place_bars(BOOL vertical, CRect& rect);
	virtual void place_windows();
	virtual void redraw_button(SECBar* bar);
	virtual void redraw_bar(int index);
	virtual void redraw_bar(SECBar* bar);
	virtual SECBar* create_window_bar();
	virtual SECBar* create_list_bar();
	virtual SECBar* do_add_window(CWnd* window, char const* name, BOOL redraw);
	virtual SECBar* do_insert_window(int index, CWnd* window, char const* name, BOOL redraw);
	virtual void draw(CDC* dc);
	virtual void open_bar(int index);
	virtual void scroll_to_bar(int old_index, int index);
	virtual void find_visible_before(int& index);
	virtual void find_visible_after(int& index);

public:
	int get_bar_count() const;
	SECBar* get_bar(int index) const;
	SECBar* get_selected_bar() const;

	int m_unknown_3c;
	int m_selected_index;
	int m_unknown_44[6];
	BOOL m_has_selection;
	int m_unknown_60[8];
	CString m_font_name;
	CBrush* m_brush;
	CObArray m_bars;
	CFont m_horizontal_font;
	CFont m_vertical_font;
	COLORREF m_unknown_ac;
	COLORREF m_unknown_b0;
	int m_unknown_b4;
}; // SIZE(SECShortcutBar, 0xb8)

#endif
