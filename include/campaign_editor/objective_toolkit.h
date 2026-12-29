// What the editor's own sources need of the bought toolkit for windows, the classes SEC*.
//
// This header is ours, not the vendor's: we have none of the toolkit's headers. The names of the
// classes, their bases and sizes and the places of the virtual functions are proven by the
// program (config/retail/editor/toolkit-classes.tsv and toolkit-virtuals.tsv).
//
// Evidence: a function that one of MFC declares has MFC's name. The other names in the vendor's
// style are those of its published class reference and user's guide, each with its page in
// config/reviews/editor/toolkit-names.tsv. Names in lower case are ours: no page names the thing.
#ifndef OBJECTIVE_TOOLKIT_H
#define OBJECTIVE_TOOLKIT_H

// afxpriv.h reads afxconv.h for conversions of text, and that one a header of ATL which our
// compiler's tree does not have. Nothing here converts text, so it is left out.
#define __AFXCONV_H__
#include <afxpriv.h>

class SECControlBarInfo;
class SECControlBarInfoEx;
class SECControlBarManager;
class SECDockContext;
class SECDockState;
class SECListBar;
class SECListBoxEdit;
class SECListBoxEditorHelper;
class SECPersistentTreeNode;
class SECWorkspaceManagerEx;
class SECWorksheet;

// Extended styles of a control bar, beside those of MFC.
#define CBRS_EX_UNIDIRECTIONAL 0x0004L // sized in one direction at a time
#define CBRS_EX_DRAWBORDERS    0x0008L
#define CBRS_EX_BORDERSPACE    0x0010L
#define CBRS_EX_FULL_ROW       0x0080L // has a row of the dock bar for itself
#define CBRS_EX_COOLBORDERS    0x0100L
#define CBRS_EX_GRIPPER        0x0200L
#define CBRS_EX_GRIPPER_CLOSE  0x0400L
#define CBRS_EX_GRIPPER_EXPAND 0x0800L
#define CBRS_EX_COOL           (CBRS_EX_COOLBORDERS | CBRS_EX_GRIPPER | CBRS_EX_GRIPPER_CLOSE | CBRS_EX_GRIPPER_EXPAND)

// Texts in the toolkit's resources: the title of the dialog by which the user changes the toolbars,
// and the status line while a bar is dragged.
#define IDS_TOOLBAR_CUSTOMIZE 0x503a
enum
{
	k_sec_drag_help_id = 0x5037
};

// The sizes and colors of the system that the toolkit's windows share.
//
// Evidence: MFC's AUX_DATA with some colors more. The members that both have go by MFC's names.
struct SECSystemData
{
	int cxBorder2;
	int cyBorder2;
	COLORREF clrBtnFace;
	COLORREF clrBtnShadow;
	COLORREF clrBtnHilite;
	COLORREF clrWindowFrame;
	COLORREF light;
	COLORREF dark_shadow;
	COLORREF window_text;
	COLORREF window;
	COLORREF selection;
	COLORREF selected_text;
	HCURSOR hcurArrow;
	HCURSOR cursors[3];
	BOOL bWin4;

	SECSystemData();
	~SECSystemData();
}; // SIZE(SECSystemData, 0x44)

extern SECSystemData g_sec_system_data;

// Whether the frame shows a tab for each window inside.
extern BOOL g_sec_shows_tabs;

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
	virtual BOOL Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, UINT nID, DWORD dwStyle,
	                    DWORD dwExStyle, const RECT& rect, CWnd* pParentWnd = NULL,
	                    CCreateContext* pContext = NULL);
	virtual BOOL Create(CWnd* pParentWnd, LPCTSTR lpszWindowName, DWORD dwStyle, DWORD dwExStyle,
	                    UINT nID, CCreateContext* pContext = NULL);
	virtual void OnUpdateCmdUI(CFrameWnd* target, BOOL disable_if_no_handler);

	virtual void GetInsideRect(CRect& rectInside) const;
	virtual SECDockContext* NewDockContext();
	virtual void SetExBarStyle(DWORD dwExStyle, BOOL bAutoUpdate = FALSE);
	virtual void ModifyBarStyleEx(DWORD dwRemove, DWORD dwAdd, BOOL bAutoUpdate = FALSE);

protected:
	virtual void DrawBorders(CDC* pDC, CRect& rect);
	virtual void GetBarInfo(SECControlBarInfo* pInfo);
	virtual void CalcInsideRect(CRect& rect, BOOL bHorz, BOOL for_gripper);

public:
	// The frame calls the first and the third of each group around the change.
	virtual void OnBarBeginDock()
	{
		OnBarDock();
	}
	virtual void OnBarDock();
	virtual void OnBarEndDock()
	{
	}
	virtual void OnBarBeginFloat()
	{
		OnBarFloat();
	}
	virtual void OnBarFloat();
	virtual void OnBarEndFloat()
	{
	}
	virtual void OnBarBeginMDIFloat() // floating in a child window of the frame
	{
		OnBarMDIFloat();
	}
	virtual void OnBarMDIFloat();
	virtual void OnBarEndMDIFloat()
	{
	}

protected:
	virtual void GetBarInfoEx(SECControlBarInfo* pInfo);
	virtual void SetBarInfoEx(SECControlBarInfo* pInfo, CFrameWnd* pFrameWnd);
	virtual void OnExtendContextMenu(CMenu* pMenu);
	// FALSE when the user has pressed the button of the gripper and nothing shall happen.
	virtual BOOL OnGripperClose()
	{
		return TRUE;
	}
	virtual BOOL OnGripperExpand()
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
	void EnableDocking(DWORD dwDockStyle);

	// Whether bars that a dock bar moves are not redrawn at once.
	static BOOL m_bOptimizedRedrawEnabled;

	CSize m_szDockHorz;
	CPoint m_ptDockHorz;
	CSize m_szDockVert;
	CSize m_szFloat;
	DWORD m_dwMRUDockingState; // the borders to dock to while docking is switched off
	float m_fPctWidth; // the share of the dock bar, along its direction
	float m_fDockedPctWidth; // the same from before the bar was floating
	DWORD m_dwExStyle;

protected:
	CRect m_rcBorderSpace;
	SECControlBarManager* m_pManager;
	SECGripperInfo m_GripperInfo;
	CRect m_rcGripperCloseButton;
	int m_close_button_state;
	CRect m_rcGripperExpandButton;
	int m_expand_button_state;
	BOOL m_can_expand;
	BOOL m_can_contract;
	BOOL m_is_horizontal;
	void* m_layout_info; // the windows inside and their places, for CBRS_EX_STRETCH_ON_SIZE
	CWnd* m_window_to_redraw; // by DoPaint
}; // SIZE(SECControlBar, 0x134)

// A button of a tool bar. Of the buttons only what a source needs is declared.
class SECStdBtn
{
public:
	virtual ~SECStdBtn();

	UINT m_nID;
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

	virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle, UINT nID, LPCTSTR lpszTitle);
	virtual BOOL CreateEx(DWORD dwExStyle, CWnd* pParentWnd, DWORD dwStyle = WS_VISIBLE | WS_CHILD | CBRS_TOP,
	                      UINT nID = AFX_IDW_TOOLBAR, LPCTSTR lpszTitle = NULL);
	virtual BOOL RemoveButton(int nIndex, BOOL bNoUpdate = FALSE);

	int CommandToIndex(UINT nID) const; // -1 for none
	SECStdBtn* get_button(int index) const
	{
		return static_cast<SECStdBtn*>(m_btns[index]);
	}
	int GetBtnCount() const
	{
		return m_btns.GetSize();
	}

	int m_unknown_134[23];
	CPtrArray m_btns;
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

	BOOL Create(CWnd* pParentWnd, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_BOTTOM,
	            UINT nID = AFX_IDW_STATUS_BAR);
	BOOL SetIndicators(const UINT* lpIDArray, int nIDCount);
	void SetPaneInfo(int nIndex, UINT nID, UINT nStyle, int cxWidth);
	BOOL SetPaneText(int nIndex, LPCTSTR lpszNewText, BOOL bUpdate = TRUE);

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

	int m_nMinHeight;
}; // SIZE(SECStatusBar, 0x138)

// A command that has another button than the picture of a tool bar resource.
struct SECBtnMapEntry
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
	SECControlBarManager(CFrameWnd* pFrameWnd);
	virtual ~SECControlBarManager();

	virtual CFrameWnd* GetFrameWnd() const;
	virtual BOOL virtual_4(SECPersistentTreeNode* node); // reads what LoadState reads from a tree of nodes
	virtual void LoadState(LPCTSTR lpszProfileName);
	virtual BOOL virtual_6(void* node_factory, SECPersistentTreeNode* node); // writes it there
	virtual void SaveState(LPCTSTR lpszProfileName);
	virtual DWORD GetBarTypeID(CControlBar* pBar) const;
	virtual SECControlBarInfoEx* CreateControlBarInfoEx(SECControlBarInfo* pBarInfo) const;
	virtual CControlBar* virtual_10(SECControlBarInfo* info); // makes the bar again

	CFrameWnd* m_frame;
};

class SECToolBarManager : public SECControlBarManager
{
	DECLARE_DYNAMIC(SECToolBarManager)

public:
	SECToolBarManager(CFrameWnd* pFrameWnd, CFrameWnd* pOwnerFrame = NULL);
	virtual ~SECToolBarManager();

	virtual SECCustomToolBar* ToolBarUnderRect(const CRect& rect) const;
	virtual SECCustomToolBar* ToolBarFromID(const UINT nToolBarID) const;
	virtual void SetDefaultDockState(); // creates and docks the toolbars that are defined
	virtual BOOL virtual_14(); // gives the toolbars the small or the large pictures
	virtual void virtual_15(); // gives every toolbar of the frame this manager and its pictures

	// The menus of the frame and of its child windows, by the numbers of their resources.
	BOOL SetMenuInfo(int nCount, UINT nIDMenu, ...);

	void DefineDefaultToolBar(UINT nID, const CString& strTitle, UINT nToolbarID, UINT& nRetButtonCount,
	                          UINT*& pRetButtonArray, DWORD dwAlignment = CBRS_ALIGN_ANY,
	                          UINT nDockBarID = AFX_IDW_DOCKBAR_TOP, UINT nDockNextToID = NULL, BOOL bDocked = TRUE,
	                          BOOL bVisible = TRUE);
	BOOL LoadToolBarResource(UINT nIDStdBmp, UINT nIDLargeBmp = 0);
	void SetButtonMap(const SECBtnMapEntry* pMap);
	void EnableCoolLook(BOOL bEnable = TRUE, DWORD dwExCoolLookStyles = CBRS_EX_COOLBORDERS | CBRS_EX_GRIPPER);

	int m_unknown_8[53];
}; // SIZE(SECToolBarManager, 0xdc)

// The dialog by which the user changes the tool bars, and its pages.
class SECToolBarSheet : public CPropertySheet
{
public:
	SECToolBarSheet(UINT nIDCaption = IDS_TOOLBAR_CUSTOMIZE, CWnd* pParentWnd = NULL, UINT iSelectPage = 0)
		: CPropertySheet(nIDCaption, pParentWnd, iSelectPage)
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

	void DefineBtnGroup(LPCTSTR lpszTitle, int nBtnCount, UINT* lpBtnIDs);
	void add_menu_group(LPCTSTR lpszTitle);
	void SetManager(SECToolBarManager* pManager);

	CObArray m_groups;
	SECToolBarManager* m_manager;
	int m_unknown_a4;
	void* m_unknown_a8; // an array that the destructor deletes
}; // SIZE(SECToolBarCmdPage, 0xac)

class SECToolBarsBase
{
public:
	SECToolBarsBase();
	virtual ~SECToolBarsBase();

	void SetManager(SECToolBarManager* pManager);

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
	virtual void toggle_mdi_child(); // moves the bar into a child window of the frame, or back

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

// Where a bar goes in a dock bar.
struct SECDockPos
{
	int row;
	int column;
	int flags; // 0x1: the row counts from the last one, 0x2: the column does, 0x4: the row is a new one
};

// How large a bar gets there.
struct SECDockSize
{
	float share; // of the row
	int height; // the width in a dock bar on the left or on the right
	int index;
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

	SECDockBar(BOOL is_floating = FALSE, BOOL is_in_mdi_child = FALSE);
	virtual ~SECDockBar();

	virtual BOOL PreTranslateMessage(MSG* message);
	virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);
	virtual void DoPaint(CDC* dc);
	virtual int GetDockedVisibleCount() const;

	virtual BOOL is_expanded(CControlBar* bar);
	virtual BOOL is_alone_in_row(CControlBar* bar);
	virtual void dock_bar_at_place(CControlBar* bar, SECDockPos const* place);
	virtual void dock_bar_at(CControlBar* bar, int column, int row);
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
	virtual int insert_bar_at_place(CControlBar* bar, SECDockPos const* place);
	virtual int insert_bar_at(CControlBar* bar, int column, int row);
	virtual int insert_bar_in_first_row(CControlBar* bar);
	virtual int insert_bar(int index, CControlBar* bar);
	virtual void get_drag_rect(CDockContext* context, CControlBar* bar, RECT const* rect, int x,
	                           int y, int* index, CRect* drag_rect, CPoint* start);
	virtual void ReDockControlBar(CControlBar* pBar, LPCRECT lpRect = NULL);
	virtual BOOL RemoveControlBar(CControlBar* pBar, int nPosExclude = -1, int nAddPlaceHolder = 0);
	virtual void move_splitter(Splitter* splitter, int distance);

	void begin_splitters();
	void end_splitters();
	void begin_client_edges();
	void end_client_edges();
	CControlBar* get_next_visible_bar(int index);
	void redraw_rows_from(int index);

	CPtrArray m_arrInvalidBars; // to redraw
	CObArray m_client_edges;
	CObArray m_splitters;
	BOOL m_is_in_mdi_child;
	DWORD m_extended_style; // from the frame's EnableDocking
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
	virtual CDockBar* CreateNewDockBar();
	virtual void FloatControlBar(CControlBar* pBar, CPoint point, DWORD dwStyle = CBRS_ALIGN_TOP);
};

class SECMDIFrameWnd : public CMDIFrameWnd
{
	DECLARE_DYNCREATE(SECMDIFrameWnd)
	DECLARE_MESSAGE_MAP()

public:
	SECMDIFrameWnd();
	virtual ~SECMDIFrameWnd();
	virtual BOOL PreTranslateMessage(MSG* message);
	virtual CFrameWnd* GetActiveFrame();
	virtual void OnSetPreviewMode(BOOL preview, CPrintPreviewState* state);
	virtual BOOL NegotiateBorderSpace(UINT command, LPRECT rect);
	virtual BOOL OnCreateClient(LPCREATESTRUCT info, CCreateContext* context);
	virtual void OnUpdateFrameTitle(BOOL add_to_title);
	virtual void OnUpdateFrameMenu(HMENU menu);

	virtual CDockBar* CreateNewDockBar();
	virtual void DockControlBarEx(CControlBar* pBar, UINT nDockBarID = 0, int nCol = 0, int nRow = 0,
	                              float fPctWidth = 1.0f, int nHeight = 150);
	virtual void DockControlBarEx(CControlBar* pBar, const SECDockPos& rDockPos, UINT nDockBarID,
	                              const SECDockSize& rDockSize);
	virtual void FloatControlBar(CControlBar* pBar, CPoint point, DWORD dwStyle = CBRS_ALIGN_TOP);
	virtual void FloatControlBarInMDIChild(CControlBar* pBar, CPoint point, DWORD dwStyle = CBRS_ALIGN_TOP);
	virtual CFrameWnd* create_mdi_child_for_bar(DWORD style, CControlBar* bar);
	// The functions named by their places are not called by the editor's sources.
	virtual void virtual_69(int, int); // makes the docked frame of the first parameter the active one
	virtual void deactivate_docked_frame(BOOL redraw);
	virtual void LoadBarState(LPCTSTR lpszProfileName);
	virtual void SaveBarState(LPCTSTR lpszProfileName) const;
	virtual void virtual_73(SECDockState const& state); // applies the state to the frame
	virtual void virtual_74(SECDockState& state); // takes it from the frame
	virtual SECControlBarManager* get_tool_bar_manager();
	virtual void SetControlBarManager(SECControlBarManager* pManager);
	virtual void CreateCaptionAppFont(CFont& font);
	virtual void CreateCaptionDocFont(CFont& font);
	virtual void DrawCaptionText();
	virtual void virtual_80(DWORD flags); // allows or forbids the system commands of the frame
	virtual HMENU get_menu();
	virtual void ActivateMenu(UINT nIDMenu);
	virtual void virtual_83(); // the buttons of a maximized child window in the menu bar, or none
	virtual void virtual_84(); // gives the Window menu of the active menu to the client window
	virtual SECMenuBar* get_menu_bar()
	{
		return m_pMenuBar;
	}
	// The third parameter is the class of the manager to make,
	// SECWorkspaceManagerEx itself by default.
	virtual SECWorkspaceManagerEx* InitWorkspaceMgrEx(const CString& strAppKey, BOOL bRegistryMode,
	                                                  CRuntimeClass* pWSClass, BOOL bSectionKey = FALSE);
	virtual CFrameWnd* virtual_87(CWnd* bar); // the docked frame in the bar
	virtual void virtual_88(CWnd* frame, BOOL is_floating); // keeps the frame's styles, or gives them back
	virtual void virtual_89(CWnd* frame); // fits the docked frame into its floating frame
	virtual void virtual_90(int, int, int);
	virtual HMENU virtual_91(UINT id); // the menu with this number
	virtual void OnSetDefaultDockPosAndSize(UINT& nDockBarID, SECDockPos& dock_pos, SECDockSize& dock_size);
	virtual void OnEnterIdle(UINT nWhy, CWnd* pWho);

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);
	virtual BOOL OnCmdMsg(UINT id, int code, void* extra, AFX_CMDHANDLERINFO* handler_info);

	void EnableDocking(DWORD dwDockStyle, DWORD dwDockStyleEx = 0);
	// Pictures of the commands in the menus. The guide calls it without
	// arguments, so both have a default.
	void EnableBmpMenus(BOOL enable, BOOL unknown);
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
	SECControlBarManager* m_pControlBarManager;
	BOOL m_is_activating;
	UINT m_uiTextAlign; // of the caption
	BOOL m_bActive;
	BOOL m_bHandleCaption;
	void* m_unknown_f8;
	int m_unknown_fc[5];
	void* m_unknown_110;
	int m_unknown_114;
	SECMenuBar* m_pMenuBar;
	void* m_menu_plug_in; // for the menu bar, or for pictures in the menus
	BOOL m_has_bmp_menus; // the parameters of EnableBmpMenus
	BOOL m_unknown_124;
	HMENU m_menu;
	int m_additional_menus[7]; // a map from numbers to menus
	UINT m_default_menu_id;
	UINT m_menu_id;
	CPtrList m_unknown_150;
	SECWorkspaceManagerEx* m_workspace_manager;
	int m_unknown_170;
	int m_default_dock_bars[5]; // an array of numbers, for OnSetDefaultDockPosAndSize
	int m_next_default_dock_bar;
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
	virtual void EnableSysCommandEx(DWORD dwScxFlags);

	virtual BOOL LoadFrame(UINT id, DWORD style, CWnd* parent, CCreateContext* context);

	UINT m_menu_id;
	int m_unknown_c8;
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

	virtual void virtual_94(LPRECT rect); // the client window with the border around it
	virtual BOOL virtual_95(SECWorksheet* sheet); // FALSE refuses the click on its tab
	virtual void AddSheet(SECWorksheet* pSheet);
	virtual void RemoveSheet(SECWorksheet* pSheet);
	virtual BOOL virtual_98(SECWorksheet* sheet); // whether the whole label fits on the tab
	virtual void virtual_99(SECWorksheet* sheet, POINT*& points, int& count); // the outline of the tab
	virtual const TCHAR* GetTabLabel(SECWorksheet* pSheet) const;
	virtual BOOL virtual_101(POINT* outline, int icon_width, RECT* rect); // the place of the label
	virtual void OnDrawTab(CDC* pDC, SECWorksheet* pSheet);
	virtual void virtual_103(CDC* dc); // draws the border around the client window
	virtual void OnDrawTabIconAndLabel(CDC* pDC, SECWorksheet* pSheet);
	virtual HICON GetTabIcon(SECWorksheet* pSheet) const;
	virtual BOOL SetTabIcon(SECWorksheet* pSheet, HICON hIcon, BOOL bRedraw = TRUE);

	void SetWorkbookMode(BOOL bEnabled = TRUE); // with a tab for each window

protected:
	afx_msg void OnDestroy();

public:
	CObArray m_sheets;
	BOOL m_bWorkbookMode;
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
	int m_nPosition;
	BOOL m_is_pressed;
}; // SIZE(SECWorksheet, 0xf4)

// What a SECListBoxEditor offers.
#define LBE_BROWSE        0x0001 // a button beside the item that is edited
#define LBE_AUTOEDIT      0x0002 // a letter or digit starts the editing
#define LBE_BUTTONS       0x0004 // the title has those of the buttons below that are set
#define LBE_TOOLTIPS      0x0008
#define LBE_SHORTCUTS     0x0010
#define LBE_DRAGNDROP     0x0020
#define LBE_NOTRAILBLANK  0x0040 // no empty item at the end
#define LBE_NEWBUTTON     0x0100
#define LBE_DELBUTTON     0x0200
#define LBE_UPBUTTON      0x0400
#define LBE_DOWNBUTTON    0x0800
#define LBE_DEFAULT                                                                                                  \
	(LBE_BROWSE | LBE_AUTOEDIT | LBE_BUTTONS | LBE_TOOLTIPS | LBE_SHORTCUTS | LBE_DRAGNDROP | LBE_NEWBUTTON \
	 | LBE_DELBUTTON | LBE_UPBUTTON | LBE_DOWNBUTTON)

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
	virtual BOOL Initialize(CWnd* pwndParent, UINT uiID, int iFlags = LBE_DEFAULT);
	virtual BOOL Initialize(UINT uiID, CWnd* pwndParent, int iFlags);

	virtual void SetQuick(BOOL bQuick = TRUE);
	virtual void StopEditing();
	virtual void OnEditingJustStarted();
	virtual void OnEditingStopped();
	virtual void OnItemRenamed(int nIndexRenamed, CString strOldName, CString strNewName);
	virtual void OnItemAdded(int nIndexNewItem, CString strTextInserted);
	virtual void OnItemMoved(int nOldIndex, int nNewIndex, CString strTextMoved, BOOL WasDragged);
	virtual BOOL OnItemDelete(int nIndexToBeDeleted, CString strTextDeleted); // FALSE to keep the item
	virtual BOOL DoAdd();
	virtual BOOL DoDelete();
	virtual BOOL DoMoveDown();
	virtual BOOL DoMoveUp();
	virtual BOOL StartEditing(TCHAR c = NULL);
	virtual int CalculateHeight(); // of the title
	virtual void CalculateButtonRectangles();
	virtual void RecycleTooltips();
	virtual void ResetEditorSizePos();
	virtual void SetButtonVisibility(int iFlags);
	virtual BOOL EditCore(int iIndex, BOOL bDelOnCancel, LPCTSTR p = NULL);
	virtual void MoveUpCore(int iIndex);
	virtual BOOL DeleteItem(int nItem);
	virtual void SetSpacesToTab(int nSpaces = 1);
	virtual void OnBrowse();

	CListBox* GetListBoxPtr() const;

protected:
	enum
	{
		NUM_BUTTONS = 4
	};

	CButton m_btnBrowse;
	CToolTipCtrl m_ToolTip;
	SECListBoxEdit* m_pEdit;
	SECListBoxEditorHelper* m_pHelper; // the list box itself
	CRect m_rcButtons[NUM_BUTTONS];
	BOOL m_bUseButton[NUM_BUTTONS];
	int m_iFlags;
	BOOL m_bInitialized;
	int m_calcdHeight; // of the title
	BOOL m_bAddInProgress;
	CString m_strRenameOldName;
	BOOL m_bEscape;
	int mnChangedLine;
	int mnNewLine;
	BOOL mbQuick; // Space advances the focus and Backspace goes back.
	int mnSpaces; // consecutive trailing spaces that finish an edit
}; // SIZE(SECListBoxEditor, 0x150)

// One bar of a SECShortcutBar: a button with its name, and the window that it opens. Only what a
// source needs is declared.
class SECBar : public CObject
{
public:
	void SetFont(const CFont* const pFont);
};

// Styles of a SECShortcutBar.
#define SEC_OBS_VERT          0x0001L
#define SEC_OBS_ANIMATESCROLL 0x0010L // the bars move when another one opens

// Evidence: AddBar (0x68050e) takes 0xeb00 and the number of bars in place of this id.
#define SEC_DEFAULT_ID (-1)

// A pile of bars, one of which is open.
class SECShortcutBar : public CWnd
{
	DECLARE_DYNCREATE(SECShortcutBar)
	DECLARE_MESSAGE_MAP()

public:
	SECShortcutBar();
	virtual ~SECShortcutBar();
	virtual BOOL PreTranslateMessage(MSG* message);

	virtual BOOL Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect,
	                    CWnd* pParentWnd, UINT nID, CCreateContext* pContext = NULL);
	virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle, UINT nID = SEC_DEFAULT_ID);

	// Here and below: the compiler gives functions of one name their places in the reverse order.
	virtual SECBar* AddBar(CWnd* pWnd, LPCTSTR lpszLabel, BOOL bRecalc = FALSE);
	virtual SECBar* AddBar(CRuntimeClass* pViewClass, LPCTSTR lpszLabel, CCreateContext* pContext = NULL,
	                       BOOL bRecalc = FALSE, UINT nID = SEC_DEFAULT_ID);
	virtual SECListBar* AddBar(LPCTSTR lpszLabel, BOOL bRecalc = FALSE);
	virtual SECBar* InsertBar(int iIndex, CWnd* pWnd, LPCTSTR lpszLabel, BOOL bRecalc = FALSE);
	virtual SECBar* InsertBar(int iIndex, CRuntimeClass* pViewClass, LPCTSTR lpszLabel,
	                          CCreateContext* pContext = NULL, BOOL bRecalc = FALSE, UINT uID = SEC_DEFAULT_ID);
	virtual SECListBar* InsertBar(int iIndex, LPCTSTR lpszLabel, BOOL bRecalc = FALSE);
	virtual void RemoveBar(int iIndex);
	virtual void RenameBar(int iIndex, LPCTSTR lpszLabel);
	virtual void ActivateBar(int nIndex); // -1 closes all
	virtual BOOL layout();
	virtual void DisableBar(int iIndex);
	virtual void EnableBar(int iIndex);

protected:
	virtual void OnStyleChange(DWORD dwRemovedStyles, DWORD dwAddedStyles);

	// FALSE when the bar shall not open, go, be disabled or enabled, and when the new window or bar
	// shall not be added.
	virtual BOOL OnChangeBar(int iIndex);
	virtual BOOL OnRemoveBar(int iIndex);
	virtual BOOL OnDisableBar(int iIndex);
	virtual BOOL OnEnableBar(int iIndex);
	virtual BOOL OnCreatePaneWnd(CWnd* pwnd);
	virtual BOOL OnCreateBar(SECBar* pbar);

	virtual void ConstructGDIObjects();
	virtual void DestructGDIObjects();
	virtual void set_sizes(int size, int button_size);
	virtual void place_bars(BOOL vertical, CRect& rect);
	virtual void place_windows();
	virtual void redraw_button(SECBar* bar);
	virtual void redraw_bar(int index);
	virtual void redraw_bar(SECBar* bar);
	virtual SECBar* CreateNewBar() const;
	virtual SECListBar* CreateNewListBar() const;
	virtual SECBar* do_add_window(CWnd* window, char const* name, BOOL redraw);
	virtual SECBar* do_insert_window(int index, CWnd* window, char const* name, BOOL redraw);
	virtual void draw(CDC* dc);
	virtual void open_bar(int index);
	virtual void scroll_to_bar(int old_index, int index);
	virtual void find_visible_before(int& index);
	virtual void find_visible_after(int& index);

public:
	int GetBarCount() const;
	SECBar* GetBarPtr(int iIndex) const; // null for a wrong index
	SECBar& GetActiveBar() const;

	int m_unknown_3c;
	int m_selected_index;
	int m_unknown_44[6];
	BOOL m_has_selection;
	int m_unknown_60;
	DWORD m_orientation; // SEC_OBS_VERT, which Create takes out of the style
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
