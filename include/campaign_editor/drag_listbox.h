// A list box whose items the user drags to another place. The line that shows where the item goes
// stands on the far side of the item under the mouse, seen from the dragged one.
//
// Evidence: the class is in the type information. The functions replace those of the class of MFC
// and have their names, except DrawSingle, which is not virtual there. The file's name is ours.
#ifndef DRAG_LISTBOX_H
#define DRAG_LISTBOX_H

class t_drag_listbox : public CDragListBox
{
public:
	virtual void DrawInsert(int nItem);
	virtual void Dropped(int nSrcIndex, CPoint pt);

private:
	void DrawSingle(int nIndex);
}; // SIZE(t_drag_listbox, 0x40)

#endif
