// A window that wants to know when the frame around it becomes an icon, and when it is a window
// again.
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
};

// Tell all windows inside of this one.
void notify_of_minimization(CWnd& window);
void notify_of_restoration(CWnd& window);

#endif
