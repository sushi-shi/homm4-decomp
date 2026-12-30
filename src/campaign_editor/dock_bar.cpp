#include "stdafx.h"

#include "dock_bar.h"

#include "fixed_size_control_bar.h"

// Two things of the toolkit that its headers do not declare: the colors and sizes of the system,
// and a function that moves a window by DeferWindowPos, or at once if there is no list. The name
// of the function is ours.
extern SEC_AUX_DATA secData;
void AFXAPI sec_reposition_window(AFX_SIZEPARENTPARAMS* layout, HWND window, RECT const* rect,
                                  UINT flags);

IMPLEMENT_DYNCREATE(t_dock_bar, SECDockBar)

BEGIN_MESSAGE_MAP(t_dock_bar, SECDockBar)
END_MESSAGE_MAP()

// Evidence: VC6 puts position.x first in both sums with ClientEdge::cx (+0x880 and +0xec6)
// when the flags and border precede position. Their grouping is chosen, not proven.
VA(0x004db080, 0x145c)
CSize t_dock_bar::CalcFixedLayout(BOOL stretch, BOOL horizontal)
{
	CSize size = CControlBar::CalcFixedLayout(stretch, horizontal);
	CSize max_size;

	if (!m_rectLayout.IsRectEmpty())
		max_size = m_rectLayout.Size();
	else
	{
		CRect frame_rect;

		GetParentFrame()->GetClientRect(&frame_rect);
		max_size = frame_rect.Size();
	}

	AFX_SIZEPARENTPARAMS layout;

	layout.hDWP = m_bLayoutQuery ? NULL : ::BeginDeferWindowPos(m_arrBars.GetSize());

	int first_changed_row = -1;
	int row_height = 0;
	int row_length = 0;
	int resizable_count = 0;
	int fixed_count = 0;
	int row_begin = 0;
	BOOL is_after_splitters = FALSE;
	BOOL is_first_splitter = TRUE;
	int border = secData.bWin4 ? 2 : 1;
	int horizontal_border = 0;
	int vertical_border = 0;
	int max_horizontal_border = 0;
	int max_vertical_border = 0;
	int total_horizontal_border = 0;
	int total_vertical_border = 0;
	BOOL is_row_begin = TRUE;
	BOOL is_first_row = TRUE;
	CPoint position(0, 0);
	CPoint first_position(0, 0);
	int total_count = 0;
	int offset = 0;
	CControlBar* last_bar = NULL;
	int last_index = m_arrBars.GetSize() - 1;

	while (last_bar == NULL && last_index >= 0)
	{
		last_bar = GetDockedControlBar(last_index--);
		if (last_bar != NULL && !last_bar->IsVisible())
			last_bar = NULL;
	}

	if (!m_bLayoutQuery)
	{
		BeginRecycleSplitters();
		BeginRecycleEdges();
	}

	int index = 0;
	SECControlBar* bar = NULL;
	void* entry = NULL;

	for (; index < m_arrBars.GetSize(); index++)
	{
		if (bar == NULL && entry == NULL)
		{
			row_begin = index;
			NormalizeRow(index, m_pBarDocked, resizable_count, fixed_count);
		}

		int count = resizable_count + fixed_count;

		total_count += count;
		bar = static_cast<SECControlBar*>(GetDockedControlBar(index));
		entry = m_arrBars[index];

		if (bar != NULL)
		{
			if (bar->IsVisible())
			{
				if (bar->IsKindOf(RUNTIME_CLASS(SECCustomToolBar))
				    || dynamic_cast<t_fixed_size_control_bar*>(bar) != NULL)
				{
					if (bar->m_dwExStyle & CBRS_EX_COOLBORDERS)
					{
						horizontal_border = 0;
						vertical_border = 0;
						if (horizontal)
						{
							if (is_row_begin)
								position.x = -1;
							if (is_first_row)
							{
								position.y = -1;
								if (resizable_count > 0)
									position.y = -3;
							}
							else if (is_after_splitters && is_row_begin)
								position.y += 2;
						}
						else
						{
							if (is_row_begin)
								position.y = -1;
							if (is_first_row)
							{
								position.x = -1;
								if (resizable_count > 0)
									position.x = -3;
							}
							else if (is_after_splitters && is_row_begin)
								position.x += 2;
						}
					}
					else
					{
						horizontal_border = border;
						vertical_border = border;
						if (horizontal)
						{
							if (is_row_begin)
								position.x = -2;
							if (is_first_row)
								position.y = -2;
							else if (is_after_splitters && is_row_begin)
								position.y += 2;
						}
						else
						{
							if (is_first_row)
								position.x = -2;
							else if (is_after_splitters && is_row_begin)
								position.x += 2;
							if (is_row_begin)
								position.y = -2;
						}
					}
				}
				else
				{
					horizontal_border = m_bFloating ? 0 : border;
					vertical_border = !m_bFloating ? border : 0;
					if (horizontal)
					{
						if (is_row_begin)
							position.x = m_bFloating ? 0 : -2;
						if (is_first_row)
							position.y = m_bFloating ? 0 : -2;
					}
					else
					{
						if (is_first_row)
							position.x = m_bFloating ? 0 : -2;
						if (is_row_begin)
							position.y = m_bFloating ? 0 : -2;
					}
				}

				if (is_first_row && is_row_begin)
					first_position = position;

				if ((m_dwStyle & CBRS_ALIGN_LEFT) && bar == last_bar)
				{
					offset = 2;

					CWnd* parent = GetParent();

					if (parent->IsKindOf(RUNTIME_CLASS(SECWorkbook))
					    && static_cast<SECWorkbook*>(parent)->m_bWorkbookMode)
						offset = 0;
				}
				else
				{
					offset = 0;

					CWnd* parent = GetParent();

					if (parent->IsKindOf(RUNTIME_CLASS(SECWorkbook))
					    && !static_cast<SECWorkbook*>(parent)->m_bWorkbookMode)
						offset = 2;
				}

				max_horizontal_border = std::_cpp_max(max_horizontal_border, horizontal_border);
				max_vertical_border = std::_cpp_max(max_vertical_border, vertical_border);
				is_row_begin = FALSE;

				DWORD mode = 0;

				if ((bar->m_dwStyle & CBRS_SIZE_DYNAMIC) && (bar->m_dwStyle & CBRS_FLOATING))
					mode |= LM_HORZ | LM_MRUWIDTH;
				else if (bar->m_dwStyle & CBRS_ORIENT_HORZ)
					mode |= LM_HORZ | LM_HORZDOCK;
				else
					mode |= LM_VERTDOCK | LM_LENGTHY;

				if (resizable_count > 0)
					mode |= LM_STRETCH;

				CSize bar_size;

				if (!m_bFloating)
				{
					bar_size = bar->CalcDynamicLayout((mode & LM_HORZ) ? max_size.cx - (count - 1) * Splitter::cx
					                                                   : max_size.cy - (count - 1) * Splitter::cy,
					                                  mode | LM_COMMIT);
				}
				else
				{
					bar_size = bar->CalcDynamicLayout(-1, mode);
					bar_size = bar->CalcDynamicLayout((mode & LM_HORZ) ? bar_size.cx : bar_size.cy, mode | LM_COMMIT);
				}

				if (horizontal)
				{
					row_length += bar_size.cx;
					row_height = __max(row_height, bar_size.cy);
				}
				else
				{
					row_length += bar_size.cy;
					row_height = __max(row_height, bar_size.cx);
				}
			}
		}
		else if (entry == NULL)
		{
			is_row_begin = TRUE;
			if (row_height != 0)
			{
				is_first_row = FALSE;
				if (horizontal)
				{
					row_length += (count - 1) * Splitter::cx - max_horizontal_border;
					size.cx = __max(size.cx, position.x + row_length);
				}
				else
				{
					row_length += (count - 1) * Splitter::cy - max_vertical_border;
					size.cy = __max(size.cy, position.y + row_length);
				}

				int i;

				if (resizable_count > 0)
				{
					if (!m_bFloating)
					{
						if (m_dwStyle & CBRS_ORIENT_HORZ)
							position.x += max_horizontal_border + 1;
						if (is_first_splitter)
						{
							if (m_dwStyle & CBRS_ALIGN_BOTTOM)
								position.y++;
							else if (m_dwStyle & CBRS_ALIGN_RIGHT)
								position.x++;
						}
					}

					if (!m_bFloating)
					{
						if (horizontal)
						{
							if (m_dwStyle & CBRS_ALIGN_TOP)
							{
								if (!m_bLayoutQuery)
									AddClientEdge(ClientEdge::Horizontal, 0, position.y, max_size.cx,
									              position.y + ClientEdge::cy);
								position.y += ClientEdge::cy;
							}
							else
							{
								if (!m_bLayoutQuery)
									AddSplitter(Splitter::RowSplitter, Splitter::Horizontal, 0, position.y,
									            max_size.cx, position.y + Splitter::cy, row_begin);
								position.y += Splitter::cy;
							}
						}
						else
						{
							if (m_dwStyle & CBRS_ALIGN_LEFT)
							{
								if (!m_bLayoutQuery)
									AddClientEdge(ClientEdge::Vertical, position.x, 0, position.x + ClientEdge::cx,
									              max_size.cy + position.y);
								position.x += ClientEdge::cx;
							}
							else
							{
								if (!m_bLayoutQuery)
									AddSplitter(Splitter::RowSplitter, Splitter::Vertical, position.x, 0,
									            position.x + Splitter::cx, max_size.cy - max_vertical_border,
									            row_begin);
								position.x += Splitter::cx;
							}
						}
					}

					for (i = row_begin; i <= index; i++)
					{
						bar = static_cast<SECControlBar*>(GetDockedControlBar(i));
						entry = m_arrBars[i];

						if (bar != NULL)
						{
							if (bar->IsVisible())
							{
								bar->m_dwExStyle &= ~CBRS_EX_DRAWBORDERS;

								DWORD mode = 0;

								if ((bar->m_dwStyle & CBRS_SIZE_DYNAMIC) && (bar->m_dwStyle & CBRS_FLOATING))
									mode |= LM_HORZ | LM_MRUWIDTH;
								else if (bar->m_dwStyle & CBRS_ORIENT_HORZ)
									mode |= LM_HORZ | LM_HORZDOCK;
								else
									mode |= LM_VERTDOCK;

								CControlBar* next_bar = NextVisibleBarThisRow(i);
								CRect rect;

								if (horizontal)
								{
									CSize bar_size;

									if (!m_bLayoutQuery)
										bar_size = bar->CalcDynamicLayout(row_height, mode | LM_COMMIT | LM_LENGTHY);
									else
										bar_size = bar->CalcDynamicLayout(-1, mode);

									int width = bar_size.cx;

									if (next_bar == NULL && !(bar->m_dwExStyle & CBRS_EX_UNIDIRECTIONAL)
									    && !(bar->m_dwStyle & CBRS_FLOATING))
									{
										width = max_size.cx - position.x;
										if (width != bar_size.cx)
											bar->CalcDynamicLayout(width, mode | LM_COMMIT);
									}
									rect.SetRect(position.x, position.y, position.x + width, position.y + bar_size.cy);
									position.x += width;

									if (next_bar != NULL)
									{
										AddSplitter(Splitter::BarSplitter, Splitter::Vertical, rect.right, rect.top,
										            rect.right + Splitter::cx, rect.top + row_height, i);
										position.x += Splitter::cx;
									}
								}
								else
								{
									CSize bar_size;

									if (!m_bLayoutQuery && !m_bFloating)
										bar_size = bar->CalcDynamicLayout(row_height, mode | LM_COMMIT);
									else
										bar_size = bar->CalcDynamicLayout(-1, mode);

									int height = bar_size.cy;

									if (next_bar == NULL && !(bar->m_dwExStyle & CBRS_EX_UNIDIRECTIONAL))
									{
										height = max_size.cy - position.y;
										if (height != bar_size.cy)
											bar->CalcDynamicLayout(height, mode | LM_COMMIT | LM_LENGTHY);
									}
									rect.SetRect(position.x, position.y, position.x + bar_size.cx, position.y + height);
									position.y += height;

									if (next_bar != NULL)
									{
										AddSplitter(Splitter::BarSplitter, Splitter::Horizontal, rect.left,
										            rect.bottom, rect.left + row_height, rect.bottom + Splitter::cy,
										            i);
										position.y += Splitter::cy;
									}
								}

								CRect old_rect;

								bar->GetWindowRect(&old_rect);
								ScreenToClient(&old_rect);

								if (rect != old_rect)
								{
									if (!(bar->m_dwStyle & CBRS_FLOATING) && bar->m_pDockContext != NULL)
										bar->m_pDockContext->m_rectMRUDockPos = rect;

									if (layout.hDWP != NULL)
									{
										if (rect.Size() == old_rect.Size())
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      (SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0)
											                          | SWP_NOSIZE);
										else
										{
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0);
											m_arrInvalidBars.Add(bar);

											if ((horizontal && rect.Height() != old_rect.Height())
											    || (!horizontal && rect.Width() != old_rect.Width()))
												first_changed_row = i;
										}
									}
								}
							}
							bar->RecalcDelayShow(&layout);
						}
						else if (entry == NULL && !m_bFloating)
						{
							if (horizontal)
							{
								if (m_dwStyle & CBRS_ALIGN_TOP)
								{
									if (!m_bLayoutQuery)
										AddSplitter(Splitter::RowSplitter, Splitter::Horizontal, 0,
										            position.y + row_height, max_size.cx,
										            position.y + row_height + Splitter::cy, row_begin);
									position.y += Splitter::cy;
								}
								else
								{
									if (!m_bLayoutQuery)
										AddClientEdge(ClientEdge::Horizontal, 0, position.y + row_height, max_size.cx,
										              position.y + row_height + ClientEdge::cy);
									position.y += ClientEdge::cy;
								}
							}
							else
							{
								if (m_dwStyle & CBRS_ALIGN_LEFT)
								{
									if (!m_bLayoutQuery)
									{
										int x = offset + position.x;

										AddSplitter(Splitter::RowSplitter, Splitter::Vertical, x + row_height, 0,
										            x + row_height + Splitter::cx,
										            max_size.cy - 2 * max_vertical_border, row_begin);
									}
									position.x += Splitter::cx;
								}
								else
								{
									if (!m_bLayoutQuery)
										AddClientEdge(ClientEdge::Vertical, position.x + row_height, 0,
										              position.x + row_height + ClientEdge::cx,
										              max_size.cy + position.y);
									position.x += ClientEdge::cx;
								}
							}
							break;
						}
					}
				}
				else
				{
					for (i = row_begin; i <= index; i++)
					{
						bar = static_cast<SECControlBar*>(GetDockedControlBar(i));
						entry = m_arrBars[i];

						if (bar != NULL)
						{
							if (bar->IsVisible())
							{
								bar->m_dwExStyle |= CBRS_EX_DRAWBORDERS;

								DWORD mode = 0;

								if ((bar->m_dwStyle & CBRS_SIZE_DYNAMIC) && (bar->m_dwStyle & CBRS_FLOATING))
									mode |= LM_HORZ | LM_MRUWIDTH;
								else if (bar->m_dwStyle & CBRS_ORIENT_HORZ)
									mode |= LM_HORZ | LM_HORZDOCK;
								else
									mode |= LM_VERTDOCK;

								CSize bar_size = bar->CalcDynamicLayout(-1, mode);
								CRect rect(position, bar_size);
								CRect old_rect;

								bar->GetWindowRect(&old_rect);
								ScreenToClient(&old_rect);

								if ((bar->m_dwExStyle & CBRS_EX_FULL_ROW) && !horizontal)
								{
									rect.bottom = max_size.cy - rect.top;
									sec_reposition_window(&layout, bar->m_hWnd, &rect,
									                      SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0);
								}
								else if (horizontal)
								{
									if (old_rect.left > rect.left && !m_bFloating)
										rect.OffsetRect(old_rect.left - rect.left, 0);

									// A bar that would leave the border on the right ends there.
									if (rect.right > max_size.cx && !m_bFloating)
									{
										int x = rect.Width() - horizontal_border;

										x = __max(max_size.cx - x, position.x);
										rect.OffsetRect(x - rect.left, 0);
									}

									if (rect != old_rect)
									{
										if (!m_bLayoutQuery && !(bar->m_dwStyle & CBRS_FLOATING)
										    && bar->m_pDockContext != NULL)
											bar->m_pDockContext->m_rectMRUDockPos = rect;

										if (rect.Size() == old_rect.Size())
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      (SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0)
											                          | SWP_NOSIZE);
										else
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0);
										m_arrInvalidBars.Add(bar);
									}
									position.x = rect.left + bar_size.cx - max_horizontal_border;
									row_length = __max(row_length, bar_size.cy);
								}
								else
								{
									if (old_rect.top > rect.top && !m_bFloating)
										rect.OffsetRect(0, old_rect.top - rect.top);

									// The same at the lower end.
									if (rect.bottom > max_size.cy && !m_bFloating)
									{
										int y = rect.Height() - max_vertical_border;

										y = __max(max_size.cy - y, position.y);
										rect.OffsetRect(0, y - rect.top);
									}

									if (rect != old_rect)
									{
										if (!m_bLayoutQuery && !(bar->m_dwStyle & CBRS_FLOATING)
										    && bar->m_pDockContext != NULL)
											bar->m_pDockContext->m_rectMRUDockPos = rect;

										if (rect.Size() == old_rect.Size())
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      (SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0)
											                          | SWP_NOSIZE);
										else
											sec_reposition_window(&layout, bar->m_hWnd, &rect,
											                      SECControlBar::m_bOptimizedRedrawEnabled ? SWP_NOREDRAW : 0);
										m_arrInvalidBars.Add(bar);
									}
									position.y = rect.top + bar_size.cy - max_vertical_border;
									row_length = __max(row_length, bar_size.cx);
								}
							}
							bar->RecalcDelayShow(&layout);
						}
						else if (entry == NULL)
							break;
					}
				}

				if (horizontal)
				{
					position.y += row_height - max_vertical_border;
					size.cy = std::_cpp_max(size.cy, position.y);
				}
				else
				{
					position.x += row_height - max_horizontal_border;
					size.cx = std::_cpp_max(size.cx, position.x);
				}
				row_height = 0;
				row_length = 0;
				is_first_splitter = FALSE;
				total_horizontal_border = std::_cpp_max(total_horizontal_border, max_horizontal_border);
				total_vertical_border = std::_cpp_max(total_vertical_border, max_vertical_border);
				max_horizontal_border = 0;
				max_vertical_border = 0;
				is_after_splitters = resizable_count > 0;
			}
		}
	}

	if (!m_bLayoutQuery)
	{
		if (layout.hDWP != NULL)
			::EndDeferWindowPos(layout.hDWP);
		EndRecycleSplitters();
		EndRecycleEdges();
		if (first_changed_row >= 0)
			InvalidateToRow(first_changed_row);
	}

	CRect rect;

	rect.SetRectEmpty();
	CalcInsideRect(rect, horizontal);

	if ((!stretch || !horizontal) && size.cx != 0)
		size.cx += rect.left - rect.right;
	if ((!stretch || horizontal) && size.cy != 0)
		size.cy += rect.top - rect.bottom;

	if (!m_bFloating && m_bBorderClientEdge)
	{
		if (m_dwStyle & CBRS_ALIGN_TOP)
			size.cy += border;
		if (m_dwStyle & CBRS_ALIGN_LEFT)
			size.cx += border;
	}
	m_pBarDocked = NULL;

	if (total_count == 0)
	{
		if (horizontal)
			size.cy = 0;
		else
			size.cx = 0;
	}
	else if (horizontal)
	{
		position.y += first_position.y;
		size.cy = position.y + (m_bFloating ? 0 : 2) + total_vertical_border;
	}
	else
	{
		position.x += first_position.x;
		size.cx = position.x + total_horizontal_border + 2;
	}
	return size;
}

VA(0x004dc4e0, 0x1b)
CSize t_floating_dock_bar::CalcFixedLayout(BOOL stretch, BOOL horizontal)
{
	return t_dock_bar::CalcFixedLayout(stretch, horizontal);
}

IMPLEMENT_DYNCREATE(t_mini_dock_frame_window, SECMiniDockFrameWnd)

BEGIN_MESSAGE_MAP(t_mini_dock_frame_window, SECMiniDockFrameWnd)
	ON_WM_CLOSE()
	ON_WM_NCLBUTTONDOWN()
	ON_WM_NCLBUTTONDBLCLK()
END_MESSAGE_MAP()

t_mini_dock_frame_window::t_mini_dock_frame_window()
	: m_dock_bar(new t_floating_dock_bar)
{
	m_dock_bar->m_bAutoDelete = FALSE;
}

VA(0x004dc770, 0x1a8)
BOOL t_mini_dock_frame_window::Create(CWnd* parent, DWORD bar_style)
{
	// Laying out waits until something is docked: the frame would flash now.
	m_bInRecalcLayout = TRUE;

	DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | MFS_MOVEFRAME | MFS_4THICKFRAME | MFS_SYNCACTIVE
	              | MFS_BLOCKSYSMENU | FWS_SNAPTOBARS;

	if (bar_style & CBRS_SIZE_DYNAMIC)
		style &= ~MFS_MOVEFRAME;

	if (!CMiniFrameWnd::CreateEx(0, NULL, &afxChNil, style, rectDefault, parent))
	{
		m_bInRecalcLayout = FALSE;
		return FALSE;
	}

	style = bar_style & (CBRS_ALIGN_LEFT | CBRS_ALIGN_RIGHT) ? CBRS_ALIGN_LEFT : CBRS_ALIGN_TOP;
	style |= bar_style & CBRS_FLOAT_MULTI;

	CMenu* system_menu = GetSystemMenu(FALSE);

	system_menu->DeleteMenu(SC_SIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_MINIMIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_MAXIMIZE, MF_BYCOMMAND);
	system_menu->DeleteMenu(SC_RESTORE, MF_BYCOMMAND);

	CString hide_text;

	if (hide_text.LoadString(AFX_IDS_HIDE))
	{
		system_menu->DeleteMenu(SC_CLOSE, MF_BYCOMMAND);
		system_menu->AppendMenu(MF_STRING | MF_ENABLED, SC_CLOSE, hide_text);
	}

	// The dock bar is made as a child of the parent and moves into this frame afterwards.
	if (!m_dock_bar->Create(parent, WS_CHILD | WS_VISIBLE | style, AFX_IDW_DOCKBAR_FLOAT))
	{
		m_bInRecalcLayout = FALSE;
		return FALSE;
	}

	m_dock_bar->SetParent(this);
	m_bInRecalcLayout = FALSE;
	return TRUE;
}

VA(0x004dc920, 0x4d)
void t_mini_dock_frame_window::RecalcLayout(BOOL notify)
{
	if (!m_bInRecalcLayout)
	{
		CMiniFrameWnd::RecalcLayout(notify);

		char title[_MAX_PATH];

		m_dock_bar->GetWindowText(title, sizeof(title));
		AfxSetWindowText(m_hWnd, title);
	}
}

VA(0x004dc970, 0x131)
void t_mini_dock_frame_window::RecalcLayout(CPoint point, BOOL notify)
{
	if (!m_bInRecalcLayout)
	{
		m_bInRecalcLayout = TRUE;
		m_nIdleFlags &= ~(idleLayout | idleNotify);

		if (GetStyle() & FWS_SNAPTOBARS)
		{
			CRect rect(0, 0, 32767, 32767);

			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposQuery, &rect, &rect, FALSE);
			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder, &rect);
			CalcWindowRect(&rect);
			SetWindowPos(NULL, point.x, point.y, rect.Width(), rect.Height(), SWP_NOACTIVATE | SWP_NOZORDER);
		}
		else
			RepositionBars(0, 0xffff, AFX_IDW_PANE_FIRST, reposExtra, &m_rectBorder);

		char title[_MAX_PATH];

		m_dock_bar->GetWindowText(title, sizeof(title));
		AfxSetWindowText(m_hWnd, title);
		m_bInRecalcLayout = FALSE;
	}
}

VA(0x004dcab0, 0xe)
void t_mini_dock_frame_window::OnClose()
{
	m_dock_bar->ShowAll(FALSE);
}

VA(0x004dcac0, 0xda)
void t_mini_dock_frame_window::OnNcLButtonDown(UINT hit_test, CPoint point)
{
	SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);

	if (hit_test == HTCAPTION)
	{
		ActivateTopParent();

		if ((m_dock_bar->m_dwStyle & CBRS_FLOAT_MULTI) == 0)
		{
			int index = 1;
			CControlBar* bar = NULL;

			while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
				bar = m_dock_bar->GetDockedControlBar(index++);
			bar->m_pDockContext->StartDrag(point);
			return;
		}
	}
	else if (hit_test >= HTSIZEFIRST && hit_test <= HTSIZELAST)
	{
		ActivateTopParent();

		int index = 1;
		CControlBar* bar = NULL;

		while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
			bar = m_dock_bar->GetDockedControlBar(index++);
		bar->m_pDockContext->StartResize(hit_test, point);
		return;
	}
	CMiniFrameWnd::OnNcLButtonDown(hit_test, point);
}

VA(0x004dcba0, 0x5a)
void t_mini_dock_frame_window::OnNcLButtonDblClk(UINT hit_test, CPoint point)
{
	if (hit_test == HTCAPTION)
	{
		ActivateTopParent();

		if ((m_dock_bar->m_dwStyle & CBRS_FLOAT_MULTI) == 0)
		{
			int index = 1;
			CControlBar* bar = NULL;

			while (bar == NULL && index < m_dock_bar->m_arrBars.GetSize())
				bar = m_dock_bar->GetDockedControlBar(index++);
			bar->m_pDockContext->ToggleDocking();
			return;
		}
	}
	Default();
}
