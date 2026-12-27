// What shows a list of armies or towns, and hears what changes in it.
#ifndef LIST_VIEWER_H
#define LIST_VIEWER_H

#include "fixed_ints.h"

class t_list_viewer
{
public:
	virtual ~t_list_viewer();

	virtual void detach() = 0; // the list is about to go
	virtual void inserted(i32 index) = 0;
	virtual void removed(i32 index) = 0;
};

#endif
