// A window with the pictures of objects of the map in rows, from which the user takes one with the
// mouse. An object can be dragged to another place, to another such window and to the map, and it
// can be changed, copied and deleted.
//
// Evidence: the names of the class and of its t_impl are in the type information. The names of the
// functions are ours; those of the virtual functions keep to the order of the alphabet, as their
// places in the table do.
#ifndef ADV_OBJECT_LISTING_WINDOW_BASE_H
#define ADV_OBJECT_LISTING_WINDOW_BASE_H

#include <memory>
#include <streambuf>

#include "abstract_bitmap.h"
#include "handler.h"
#include "owned_ptr.h"
#include "screen_point.h"

class t_editor_adv_object;

// The size of the pictures in the lists of the editor.
extern t_screen_point const k_adv_object_thumbnail_size;

class t_adv_object_listing_window_base : public CWnd
{
public:
	class t_impl;

	// The format under which objects are dragged and stand in the clipboard. The program
	// registers it when it starts.
	static void       set_clipboard_format(CLIPFORMAT format);
	static CLIPFORMAT get_clipboard_format();

	t_adv_object_listing_window_base(CWnd* parent, char const* window_name);
	                                                 // throw(
	                                                 // t_constructor_failure<t_adv_object_listing_window_base>
	                                                 // )
	virtual ~t_adv_object_listing_window_base();

	t_screen_point             get_cell_size() const; // with the frame and the space around the picture
	t_editor_adv_object const* get_selected_object() const;
	int                        get_selection() const; // -1 for none
	void                       offset_selection(int offset);
	void                       redraw();
	void                       select_object(int index);
	void                       set_context_menu_handler(t_handler_1<CMenu*> handler);
	// Whether an object of another window is moved, and not copied, without a key.
	void                       set_moves_by_default(bool value);
	void                       set_selection(int index); // draws nothing
	void                       update_scroll_bar();
	void                       update_tool_tips();

	virtual t_editor_adv_object&                     get_adv_object(int index) = 0;
	virtual t_editor_adv_object const&               get_adv_object(int index) const = 0;
	virtual t_screen_point                           get_image_size() const = 0;
	virtual int                                      get_num_objects() const = 0;
	virtual t_abstract_bitmap<unsigned short> const& get_thumbnail(int index, bool is_selected) = 0;
	virtual void insert_adv_object(int index, std::auto_ptr<t_editor_adv_object> object) = 0;
	// Whether the dragged object is from this window. The data was written by write_drag_data.
	virtual bool is_own_drag_data(std::streambuf& stream) const = 0;
	virtual void move_adv_object(int index, int new_index) = 0;
	virtual void remove_adv_object(int index) = 0;
	virtual void replace_adv_object(int index, std::auto_ptr<t_editor_adv_object> object) = 0;
	virtual void write_drag_data(std::streambuf& stream) const = 0;

protected:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnPaint();
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnEditProperties();
	afx_msg void OnEditDelete();
	afx_msg void OnEditCut();
	afx_msg void OnUpdateEditCut(CCmdUI* pCmdUI);
	afx_msg void OnEditCopy();
	afx_msg void OnUpdateEditCopy(CCmdUI* pCmdUI);
	afx_msg void OnEditPaste();
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
	afx_msg void OnPasteObject();
	afx_msg BOOL OnToolTipText(UINT id, NMHDR* pNMHDR, LRESULT* pResult);
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_adv_object_listing_window_base, 0x40)

#endif
