#include "stdafx.h"

#include "minimization_noticer.h"

namespace
{
	template <void (t_minimization_noticer::*k_function)()>
	class t_notification
	{
	public:
		void operator()(t_minimization_noticer& noticer) const
		{
			(noticer.*k_function)();
		}
	};

	template <class t_function>
	void notify_descendants(CWnd& window, t_function function)
	{
		for (CWnd* child = window.GetWindow(GW_CHILD); child != NULL; child = child->GetNextWindow())
		{
			t_minimization_noticer* noticer = dynamic_cast<t_minimization_noticer*>(child);

			if (noticer != NULL)
				function(*noticer);
			notify_descendants(*child, function);
		}
	}
}

VA(0x005ffd50, 0x1)
void t_minimization_noticer::on_minimize()
{
}

void t_minimization_noticer::on_restore()
{
}

VA(0x005ffd60, 0x65)
void notify_of_minimization(CWnd& window)
{
	notify_descendants(window, t_notification<&t_minimization_noticer::on_minimize>());
}

VA(0x005ffdd0, 0x65)
void notify_of_restoration(CWnd& window)
{
	notify_descendants(window, t_notification<&t_minimization_noticer::on_restore>());
}
