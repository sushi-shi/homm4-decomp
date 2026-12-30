// A list box whose items the user drags to another place. The line that shows where the item goes
// stands on the far side of the item under the mouse, seen from the dragged one.
#ifndef DRAG_LISTBOX_H
#define DRAG_LISTBOX_H

#include "fixed_ints.h"

class t_drag_listbox : public CDragListBox
{
public:
	virtual void DrawInsert(i32 nItem);
	virtual void Dropped(i32 nSrcIndex, CPoint pt);

private:
	void DrawSingle(i32 nIndex);
};

#endif
