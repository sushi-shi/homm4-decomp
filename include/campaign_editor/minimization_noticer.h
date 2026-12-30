// A window that wants to know when the frame around it becomes an icon, and when it is a window
// again.
//
// Evidence: the name of the class is in the type information. The names of the functions and of
// the file are ours; the unit stands between mini_map_window and named_event_list_dialog.
#ifndef MINIMIZATION_NOTICER_H
#define MINIMIZATION_NOTICER_H

class t_minimization_noticer
{
public:
	virtual void on_minimize();
	virtual void on_restore();

protected:
	~t_minimization_noticer()
	{
	}
}; // SIZE(t_minimization_noticer, 0x4)

// Tell all windows inside of this one.
void notify_of_minimization(CWnd& window);
void notify_of_restoration(CWnd& window);

#endif
