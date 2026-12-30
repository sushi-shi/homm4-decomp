// A list box whose items the user drags to another place. The line that shows where the item goes
// stands on the far side of the item under the mouse, seen from the dragged one.
#ifndef DRAG_LISTBOX_H
#define DRAG_LISTBOX_H

class t_drag_listbox : public CDragListBox
{
public:
	virtual void DrawInsert(int nItem);
	virtual void Dropped(int nSrcIndex, CPoint pt);

private:
	void DrawSingle(int nIndex);
};

#endif
