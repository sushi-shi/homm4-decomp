#include "stdafx.h"

#include "fixed_size_control_bar.h"

#include <stdlib.h>

#include "constructor_failure.h"

// The toolkit's colors and sizes of the system. Its headers do not declare the variable.
extern SEC_AUX_DATA secData;

namespace
{
	// Drags a bar that keeps its size: what the user drags has the same form everywhere.
	class t_dock_context : public SECDockContext
	{
	public:
		t_dock_context(CControlBar* bar) : SECDockContext(bar)
		{
		}

		virtual void StartDrag(CPoint point);

	private:
		void EndDrag();
		BOOL Track();
	};

	// Moves the rectangle so that the point is in it.
	// Retail bug: the height of the border should count for y.
	void move_to_point(CRect& rect, CPoint point)
	{
		int dx = (point.x < rect.left) ? (point.x - rect.left)
		         : (point.x > rect.right) ? (point.x - rect.right + secData.cxBorder2)
		                                  : 0;
		int dy = (point.y < rect.top) ? (point.y - rect.top)
		         : (point.y > rect.bottom) ? (point.y - rect.bottom + secData.cxBorder2)
		                                   : 0;
		rect.OffsetRect(dx, dy);
	}

	VA(0x005c1590, 0x31d)
	void t_dock_context::StartDrag(CPoint point)
	{
		m_bDragging = TRUE;
		m_ptStartDrag = point;
		m_nPosDockingRow = -1;
		AfxGetMainWnd()->SendMessage(WM_SETMESSAGESTRING, IDS_SEC_STARTDOCKING);

		InitLoop();

		CRect rect;
		m_pBar->GetWindowRect(rect);
		m_ptLast = point;

		CSize horizontal_size = m_pBar->CalcDynamicLayout(-1, LM_HORZ | LM_HORZDOCK);
		CSize vertical_size = m_pBar->CalcDynamicLayout(-1, LM_VERTDOCK);
		m_rectDragHorz = CRect(rect.TopLeft(), horizontal_size);
		m_rectDragVert = CRect(rect.TopLeft(), vertical_size);
		m_rectFrameDragHorz = CRect(rect.TopLeft(), m_pBar->CalcDynamicLayout(-1, LM_HORZ));
		m_rectFrameDragVert = CRect(rect.TopLeft(), m_pBar->CalcDynamicLayout(-1, 0));

		CMiniFrameWnd::CalcBorders(&m_rectFrameDragHorz);
		CMiniFrameWnd::CalcBorders(&m_rectFrameDragVert);
		m_rectFrameDragHorz.InflateRect(-secData.cxBorder2, -secData.cyBorder2);
		m_rectFrameDragVert.InflateRect(-secData.cxBorder2, -secData.cyBorder2);

		move_to_point(m_rectDragHorz, point);
		move_to_point(m_rectDragVert, point);
		move_to_point(m_rectFrameDragHorz, point);
		move_to_point(m_rectFrameDragVert, point);

		m_dwOverDockStyle = CanDock();
		Move(point);
		Track();
	}

	VA(0x005c18b0, 0x165)
	void t_dock_context::EndDrag()
	{
		int const k_drag_threshold = 4;

		if (m_dwOverDockStyle != 0
		    && (!m_pBar->IsFloating()
		        || (m_pBar->IsFloating()
		            && abs(m_ptLast.y - m_ptStartDrag.y) + abs(m_ptLast.x - m_ptStartDrag.x) > k_drag_threshold)))
		{
			SECDockContext::EndDrag();
			return;
		}

		CancelLoop();
		if ((m_dwStyle & CBRS_SIZE_DYNAMIC) || ((m_dwStyle & CBRS_ORIENT_HORZ) && !m_bFlip)
		    || ((m_dwStyle & CBRS_ORIENT_VERT) && m_bFlip))
			m_dwMRUFloatStyle = CBRS_ALIGN_TOP;
		else
			m_dwMRUFloatStyle = CBRS_ALIGN_LEFT;
		m_dwMRUFloatStyle |= m_dwDockStyle & CBRS_FLOAT_MULTI;
		m_ptMRUFloatPos = m_rectFrameDragVert.TopLeft();

		if (m_pDockSite->IsKindOf(RUNTIME_CLASS(SECMDIFrameWnd)))
			static_cast<SECMDIFrameWnd*>(m_pDockSite)->FloatControlBar(m_pBar, m_ptMRUFloatPos, m_dwMRUFloatStyle);
		else if (m_pDockSite->IsKindOf(RUNTIME_CLASS(SECFrameWnd)))
			static_cast<SECFrameWnd*>(m_pDockSite)->FloatControlBar(m_pBar, m_ptMRUFloatPos, m_dwMRUFloatStyle);
		else
			m_pDockSite->FloatControlBar(m_pBar, m_ptMRUFloatPos, m_dwMRUFloatStyle);
		m_bDragging = FALSE;
	}

	// MFC's CDockContext::Track with the functions of the toolkit.
	VA(0x005c1a20, 0x168)
	BOOL t_dock_context::Track()
	{
		if (::GetCapture() != NULL)
			return FALSE;

		m_pBar->SetCapture();
		while (CWnd::GetCapture() == m_pBar)
		{
			MSG message;
			if (!::GetMessage(&message, NULL, 0, 0))
			{
				AfxPostQuitMessage(message.wParam);
				break;
			}

			switch (message.message)
			{
			case WM_LBUTTONUP:
				if (m_bDragging)
					EndDrag();
				else
					EndResize();
				return TRUE;
			case WM_MOUSEMOVE:
				if (m_bDragging)
					Move(message.pt);
				else
					Stretch(message.pt);
				break;
			case WM_KEYUP:
				if (m_bDragging)
					OnKey(static_cast<int>(message.wParam), FALSE);
				break;
			case WM_KEYDOWN:
				if (m_bDragging)
					OnKey(static_cast<int>(message.wParam), TRUE);
				if (message.wParam == VK_ESCAPE)
				{
					CancelLoop();
					return FALSE;
				}
				break;
			case WM_RBUTTONDOWN:
				CancelLoop();
				return FALSE;
			default:
				DispatchMessage(&message);
				break;
			}
		}

		CancelLoop();
		return FALSE;
	}
}

BEGIN_MESSAGE_MAP(t_fixed_size_control_bar, SECControlBar)
	ON_WM_WINDOWPOSCHANGING()
END_MESSAGE_MAP()

VA(0x005c1ba0, 0x12)
t_fixed_size_control_bar::t_fixed_size_control_bar()
{
}

VA(0x005c1bf0, 0x156)
t_fixed_size_control_bar::t_fixed_size_control_bar(t_creation_info const& info)
{
	if (!create(info.class_name, info.window_name, info.id, info.style, info.extended_style, info.size,
	            info.parent))
		throw t_constructor_failure<t_fixed_size_control_bar>();
}

VA(0x005c1eb0, 0x69)
bool t_fixed_size_control_bar::create(char const* class_name, char const* window_name, UINT id,
                                      DWORD style, DWORD extended_style, CSize const& size,
                                      CWnd* parent)
{
	m_size = size;
	style = (style & ~CBRS_SIZE_DYNAMIC) | CBRS_SIZE_FIXED;
	extended_style = (extended_style & ~CBRS_EX_GRIPPER_EXPAND) | CBRS_EX_UNIDIRECTIONAL;
	return SECControlBar::Create(class_name, window_name, id, style, extended_style,
	                             CRect(0, 0, 0, 0), parent) != 0;
}

VA(0x005c1f20, 0xa9)
CSize t_fixed_size_control_bar::CalcDynamicLayout(int length, DWORD mode)
{
	CSize size = m_size;

	if (m_dwExStyle & CBRS_EX_GRIPPER)
	{
		size.cx += 2 * m_GripperInfo.m_nGripperOffSidePadding;
		size.cy += 2 * m_GripperInfo.m_nGripperOffSidePadding;
		if (!IsFloating())
		{
			if (mode & LM_HORZ)
				size.cx += m_GripperInfo.GetWidth() - m_GripperInfo.m_nGripperOffSidePadding;
			else
				size.cy += m_GripperInfo.GetHeight() - m_GripperInfo.m_nGripperOffSidePadding;
		}
	}
	else if (m_dwExStyle & CBRS_EX_BORDERSPACE)
	{
		size.cx += m_rcBorderSpace.left + m_rcBorderSpace.right;
		size.cy += m_rcBorderSpace.top + m_rcBorderSpace.bottom;
	}

	if ((mode & LM_COMMIT) && IsFloating())
	{
		size.cx -= 2;
		size.cy -= 2;
	}
	return size;
}

VA(0x005c1fd0, 0xe7)
void t_fixed_size_control_bar::GetInsideRect(CRect& rect) const
{
	GetClientRect(rect);

	BOOL horizontal = m_dwStyle & CBRS_ORIENT_HORZ;
	if (m_dwExStyle & CBRS_EX_GRIPPER)
	{
		rect.left += m_GripperInfo.m_nGripperOffSidePadding;
		rect.top += m_GripperInfo.m_nGripperOffSidePadding;
		rect.right -= m_GripperInfo.m_nGripperOffSidePadding;
		rect.bottom -= m_GripperInfo.m_nGripperOffSidePadding;
		if (!IsFloating())
		{
			if (horizontal)
				rect.left += const_cast<SECGripperInfo&>(m_GripperInfo).GetWidth()
				             - m_GripperInfo.m_nGripperOffSidePadding;
			else
				rect.top += const_cast<SECGripperInfo&>(m_GripperInfo).GetHeight()
				            - m_GripperInfo.m_nGripperOffSidePadding;
		}
	}
	else if (m_dwExStyle & CBRS_EX_BORDERSPACE)
	{
		rect.left += m_rcBorderSpace.left;
		rect.right -= m_rcBorderSpace.right;
		rect.top += m_rcBorderSpace.top;
		rect.bottom -= m_rcBorderSpace.bottom;
	}
}

VA(0x005c20c0, 0x141)
void t_fixed_size_control_bar::DrawBorders(CDC* dc, CRect& rect)
{
	if (!(m_dwStyle & CBRS_BORDER_ANY))
		return;

	if (m_dwExStyle & CBRS_EX_COOLBORDERS)
	{
		COLORREF color = (m_dwStyle & CBRS_BORDER_3D) ? secData.clrBtnHilite : secData.clrBtnShadow;

		if (m_dwStyle & CBRS_BORDER_LEFT)
			dc->FillSolidRect(0, 0, 1, rect.Height() - 1, color);
		if (m_dwStyle & CBRS_BORDER_TOP)
			dc->FillSolidRect(0, 0, rect.Width() - 1, 1, color);
		if (m_dwStyle & CBRS_BORDER_RIGHT)
			dc->FillSolidRect(rect.right, 1, -1, rect.Height() - 2, secData.clrBtnShadow);
		if (m_dwStyle & CBRS_BORDER_BOTTOM)
			dc->FillSolidRect(0, rect.bottom, rect.Width() - 1, -1, secData.clrBtnShadow);

		if (!m_pDockContext)
		{
			dc->FillSolidRect(0, 0, rect.Width(), 1, secData.clrBtnShadow);
			dc->FillSolidRect(0, 1, rect.Width(), 1, secData.clrBtnHilite);
		}
	}
	else if (!rect.IsRectEmpty())
	{
		rect.right--;
		rect.bottom--;
	}

	SECControlBar::DrawBorders(dc, rect);
}

VA(0x005c2210, 0x58)
SECDockContext* t_fixed_size_control_bar::NewDockContext()
{
	return new t_dock_context(this);
}

// The control bar of MFC would add the borders to the size.
VA(0x005c2270, 0x23)
void t_fixed_size_control_bar::OnWindowPosChanging(WINDOWPOS* position)
{
	DWORD style = m_dwStyle;
	m_dwStyle &= ~CBRS_BORDER_ANY;
	CControlBar::OnWindowPosChanging(position);
	m_dwStyle = style;
}
