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
	virtual int OnToolHitTest(CPoint point, TOOLINFO* info) const;
	virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);
	virtual CSize CalcDynamicLayout(int length, DWORD mode);
	virtual void DoPaint(CDC* dc);

	// The compiler gives functions of one name their places in the reverse order.
	virtual BOOL Create(char const* class_name, char const* window_name, UINT id, DWORD style,
	                    DWORD extended_style, RECT const& rect, CWnd* parent,
	                    CCreateContext* context);
	virtual BOOL Create(CWnd* parent, char const* window_name, DWORD style, DWORD extended_style,
	                    UINT id, CCreateContext* context);
	virtual void OnUpdateCmdUI(CFrameWnd* target, BOOL disable_if_no_handler);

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
	void EnableDocking(DWORD style);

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

// A button of a tool bar. Of the buttons only what a source needs is declared.
class SECStdBtn
{
public:
	virtual ~SECStdBtn();

	UINT m_id;
};

// A button that is a window.
class SECWndBtn : public SECStdBtn
{
};

class SECComboBtn : public CComboBox, public SECWndBtn
{
	DECLARE_DYNCREATE(SECComboBtn)
};

// A tool bar whose buttons the user can change. Only what a source needs is declared.
class SECCustomToolBar : public SECControlBar
{
	DECLARE_DYNCREATE(SECCustomToolBar)

public:
	SECCustomToolBar();
	virtual ~SECCustomToolBar();

	virtual BOOL virtual_88(int, int, int, int);
	virtual void virtual_89(int, int, int, int, int);
	virtual void remove_button(int index, BOOL unknown = FALSE);

	int find_button(UINT id) const; // -1 for none
	SECStdBtn* get_button(int index) const
	{
		return static_cast<SECStdBtn*>(m_buttons[index]);
	}
	int get_button_count() const
	{
		return m_buttons.GetSize();
	}

	int m_unknown_134[23];
	CPtrArray m_buttons;
}; // SIZE(SECCustomToolBar, 0x1a4)

// The menu of a frame as a tool bar.
class SECMenuBar : public SECCustomToolBar
{
	DECLARE_DYNCREATE(SECMenuBar)

public:
	SECMenuBar();
	virtual ~SECMenuBar();

	int m_unknown_1a4[18];
}; // SIZE(SECMenuBar, 0x1ec)

class SECMDIMenuBar : public SECMenuBar
{
	DECLARE_DYNCREATE(SECMDIMenuBar)

public:
	SECMDIMenuBar();
	virtual ~SECMDIMenuBar();

	int m_unknown_1ec[31];
}; // SIZE(SECMDIMenuBar, 0x268)

// The line at the lower border of a frame. The functions have the code of those of MFC's
// CStatusBar.
class SECStatusBar : public SECControlBar
{
	DECLARE_DYNCREATE(SECStatusBar)

public:
	SECStatusBar();
	virtual ~SECStatusBar();

	BOOL Create(CWnd* parent, DWORD style = WS_CHILD | WS_VISIBLE | CBRS_BOTTOM,
	            UINT id = AFX_IDW_STATUS_BAR);
	BOOL SetIndicators(UINT const* ids, int count);
	void SetPaneInfo(int index, UINT id, UINT style, int width);
	BOOL SetPaneText(int index, char const* text, BOOL update = TRUE);

	virtual void DrawItem(DRAWITEMSTRUCT* item);

	int m_unknown_134;
}; // SIZE(SECStatusBar, 0x138)

// A command that has another button than the picture of a tool bar resource.
struct SECButtonInfo
{
	void const* button_class;
	UINT id;
	DWORD style;
	UINT control_id;
	DWORD control_style;
	WORD width;
	WORD smallest_width;
	int height; // with the open list
	int unknown_1c;
};

// Has all the tool bars of a frame, and knows how they stand at first. Only what a source needs is
// declared.
class SECControlBarManager : public CObject
{
	DECLARE_DYNAMIC(SECControlBarManager)

public:
	SECControlBarManager(CFrameWnd* frame);
	virtual ~SECControlBarManager();

	virtual void virtual_3();
	virtual void virtual_4(int);
	virtual void virtual_5(int);
	virtual void virtual_6(int, int);
	virtual void virtual_7(int);
	virtual void virtual_8(int);
	virtual void virtual_9(int);
	virtual void virtual_10(int);

	CFrameWnd* m_frame;
};

class SECToolBarManager : public SECControlBarManager
{
	DECLARE_DYNAMIC(SECToolBarManager)

public:
	SECToolBarManager(CFrameWnd* frame, void* unknown = NULL);
	virtual ~SECToolBarManager();

	virtual void virtual_11(int);
	virtual void virtual_12(int);
	virtual void create_tool_bars(); // that are defined
	virtual void virtual_14();
	virtual void virtual_15();

	// Gives the pictures of the menus' commands to the menu bar.
	static BOOL add_menus(SECToolBarManager* manager, int count, ...);

	void define_tool_bar(UINT id, CString const& name, UINT resource_id, UINT& button_count, UINT*& button_ids,
	                     DWORD docking = CBRS_ALIGN_ANY, UINT dock_bar_id = AFX_IDW_DOCKBAR_TOP,
	                     BOOL unknown_1 = FALSE, BOOL unknown_2 = TRUE, BOOL is_visible = TRUE);
	BOOL load_pictures(UINT resource_id, UINT large_resource_id);
	void set_button_infos(SECButtonInfo const* infos);
	void set_look(DWORD look, DWORD unknown);

	int m_unknown_8[53];
}; // SIZE(SECToolBarManager, 0xdc)

// The dialog by which the user changes the tool bars, and its pages.
class SECToolBarSheet : public CPropertySheet
{
public:
	SECToolBarSheet()
		: CPropertySheet(0x503a)
	{
	}

protected:
	DECLARE_MESSAGE_MAP()
};

class SECToolBarCmdPage : public CPropertyPage
{
	DECLARE_DYNCREATE(SECToolBarCmdPage)

public:
	SECToolBarCmdPage(UINT template_id = 0x501d, UINT caption_id = 201);
	virtual ~SECToolBarCmdPage();

	void add_group(char const* name, UINT button_count, UINT const* button_ids);
	void add_menu_group(char const* name);
	void set_manager(SECToolBarManager* manager);

	CObArray m_groups;
	int m_unknown_a0[3];
}; // SIZE(SECToolBarCmdPage, 0xac)

class SECToolBarsBase
{
public:
	SECToolBarsBase();
	virtual ~SECToolBarsBase();

	void set_manager(SECToolBarManager* manager);

	int m_unknown_4[7];
}; // SIZE(SECToolBarsBase, 0x20)

class SECToolBarsPage : public CPropertyPage, public SECToolBarsBase
{
	DECLARE_DYNCREATE(SECToolBarsPage)

public:
	SECToolBarsPage();
	virtual ~SECToolBarsPage();

	int m_unknown_ac[18];
}; // SIZE(SECToolBarsPage, 0xf4)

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
	DECLARE_MESSAGE_MAP()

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

class SECMDIFrameWnd : public CMDIFrameWnd
{
	DECLARE_DYNCREATE(SECMDIFrameWnd)
	DECLARE_MESSAGE_MAP()

public:
	struct t_dock_share
	{
		float share;
		int length;
		int index;
	};

	SECMDIFrameWnd();
	virtual ~SECMDIFrameWnd();
	virtual BOOL PreTranslateMessage(MSG* message);
	virtual CFrameWnd* GetActiveFrame();
	virtual void OnSetPreviewMode(BOOL preview, CPrintPreviewState* state);
	virtual BOOL NegotiateBorderSpace(UINT command, LPRECT rect);
	virtual BOOL OnCreateClient(LPCREATESTRUCT info, CCreateContext* context);
	virtual void OnUpdateFrameTitle(BOOL add_to_title);
	virtual void OnUpdateFrameMenu(HMENU menu);

	virtual CDockBar* create_dock_bar();
	virtual void dock_control_bar(CControlBar* bar, UINT dock_bar_id, int top, int left,
	                              float share, int length);
	virtual void dock_control_bar(CControlBar* bar, RECT const* rect, UINT dock_bar_id,
	                              t_dock_share const* share);
	virtual void FloatControlBar(CControlBar* bar, CPoint point, DWORD style = CBRS_ALIGN_TOP);
	// The functions named by their places are not called by the editor's sources.
	virtual void virtual_67(CControlBar* bar, CPoint point, DWORD style);
	virtual CMiniDockFrameWnd* create_floating_frame(CFrameWnd* parent, DWORD style);
	virtual void virtual_69(int, int);
	virtual void deactivate_docked_frame(BOOL redraw);
	virtual void load_bar_state(char const* profile_name);
	virtual void save_bar_state(char const* profile_name) const;
	virtual void virtual_73(int);
	virtual void virtual_74(int);
	virtual void* get_tool_bar_manager();
	virtual void set_tool_bar_manager(void* manager);
	virtual void create_menu_font(CFont* font);
	virtual void create_menu_font_2(CFont* font);
	virtual void virtual_79();
	virtual void virtual_80(int);
	virtual HMENU get_menu();
	virtual void virtual_82(int);
	virtual void virtual_83();
	virtual void virtual_84();
	virtual SECMenuBar* get_menu_bar()
	{
		return m_menu_bar;
	}
	virtual void* virtual_86(int, int, CRuntimeClass*, int);
	virtual CFrameWnd* virtual_87(CWnd* window);
	virtual void virtual_88(int, int);
	virtual void virtual_89(int);
	virtual void virtual_90(int, int, int);
	virtual void virtual_91(int);
	virtual void virtual_92(int, int, int);
	virtual void virtual_93(UINT why, CWnd* who);

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);
	virtual BOOL OnCmdMsg(UINT id, int code, void* extra, AFX_CMDHANDLERINFO* handler_info);

	void EnableDocking(DWORD style, DWORD extended_style = 0);
	void set_menu_bar_options(BOOL unknown_1, BOOL unknown_2);
	void ShowControlBar(CControlBar* bar, BOOL show, BOOL delay);

protected:
	virtual BOOL OnCommand(WPARAM wparam, LPARAM lparam);
	virtual LRESULT DefWindowProc(UINT message, WPARAM wparam, LPARAM lparam);
	virtual LRESULT WindowProc(UINT message, WPARAM wparam, LPARAM lparam);
	afx_msg int OnCreate(CREATESTRUCT* info);

public:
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
	DECLARE_MESSAGE_MAP()

public:
	SECMDIChildWnd();
	virtual ~SECMDIChildWnd();
	virtual void OnUpdateFrameMenu(BOOL active, CWnd* activate, HMENU menu);
	virtual void update_frame_menu(CWnd* activate);
	virtual void virtual_64(DWORD flags);

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);

	int m_unknown_c4[2];
	HMENU m_menu;
	void* m_unknown_d0;
	int m_unknown_d4[5];

protected:
	virtual LRESULT DefWindowProc(UINT message, WPARAM wparam, LPARAM lparam);
	afx_msg void OnSize(UINT nType, int cx, int cy);
}; // SIZE(SECMDIChildWnd, 0xe8)

class SECWorkbookClient;

// A frame that shows a tab for each of the windows inside.
class SECWorkbook : public SECMDIFrameWnd
{
	DECLARE_DYNCREATE(SECWorkbook)
	DECLARE_MESSAGE_MAP()

public:
	SECWorkbook();
	virtual ~SECWorkbook();
	virtual int OnToolHitTest(CPoint point, TOOLINFO* info) const;
	virtual void RecalcLayout(BOOL notify = TRUE);
	virtual BOOL CreateClient(LPCREATESTRUCT info, CMenu* menu);

	virtual void virtual_94(int);
	virtual void virtual_95(int);
	virtual void virtual_96(int);
	virtual void virtual_97(int);
	virtual void virtual_98(int);
	virtual void virtual_99(int, int, int);
	virtual void virtual_100(int);
	virtual void virtual_101(int, int, int);
	virtual void virtual_102(int, int);
	virtual void virtual_103(int);
	virtual void virtual_104(int, int);
	virtual void virtual_105(int);
	virtual void virtual_106(int, int, int);

	void show_tabs(BOOL show);

protected:
	afx_msg void OnDestroy();

public:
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
	DECLARE_MESSAGE_MAP()

public:
	SECWorksheet();
	virtual ~SECWorksheet();
	virtual void OnUpdateFrameMenu(BOOL active, CWnd* activate, HMENU menu);

protected:
	virtual void OnUpdateFrameTitle(BOOL add_to_title);

public:
	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);

	HICON m_icon;
	int m_index;
	BOOL m_unknown_f0;
}; // SIZE(SECWorksheet, 0xf4)

// A list box whose items the user can edit in place, with a title above it that has buttons for a
// new item, for deleting and for moving one. The dialog's own list box is replaced by it.
class SECListBoxEditor : public CWnd
{
	DECLARE_MESSAGE_MAP()

public:
	SECListBoxEditor();
	virtual ~SECListBoxEditor();
	virtual BOOL PreTranslateMessage(MSG* message);

	// Takes the place of the parent's list box with this number. The compiler gives the two their
	// places in the reverse order.
	virtual BOOL attach(CWnd* parent, UINT id, DWORD flags);
	virtual BOOL attach(UINT id, CWnd* parent, DWORD flags);

	virtual void set_tab_on_space(BOOL enabled);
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
	virtual void set_spaces_to_tab(int count);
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
	BOOL m_tab_on_space; // Space advances the focus and Backspace goes back.
	int m_spaces_to_tab; // consecutive trailing spaces that finish an edit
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
	DECLARE_MESSAGE_MAP()

public:
	SECShortcutBar();
	virtual ~SECShortcutBar();
	virtual BOOL PreTranslateMessage(MSG* message);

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
	int m_unknown_60;
	// Create separates the direction from the flags used by select_bar.
	DWORD m_orientation;
	DWORD m_style;
	CRuntimeClass* m_window_bar_class;
	CRuntimeClass* m_list_bar_class;
	CRuntimeClass* m_list_class;
	int m_size;
	int m_button_size;
	CString m_font_name;
	CBrush* m_brush;
	CObArray m_bars;
	CFont m_horizontal_font;
	CFont m_vertical_font;
	COLORREF m_text_color;
	COLORREF m_face_color;
	int m_unknown_b4;
}; // SIZE(SECShortcutBar, 0xb8)

#endif
