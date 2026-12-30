// The menu of an object, on the map and in a list of objects.
#ifndef ADV_OBJECT_MENU_H
#define ADV_OBJECT_MENU_H

#include "handler.h"

// Asks for the properties of the object or for its deletion; the window receives the command. The
// handler, if there is one, adds further items.
void track_adv_object_menu(CWnd& window, CPoint point, t_handler_1<CMenu*> add_items = t_handler_1<CMenu*>());

#endif
