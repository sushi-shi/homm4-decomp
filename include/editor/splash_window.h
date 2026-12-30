// Says that the editor is being loaded. In the original it stands in campaign_editor.cpp.
#ifndef EDITOR_SPLASH_WINDOW_H
#define EDITOR_SPLASH_WINDOW_H

#include "dialogs/Desktop.h"

namespace editor
{
	// It shows until it goes.
	class t_splash_window
	{
	public:
		explicit t_splash_window(dialogs::Desktop& desktop);

	private:
		dialogs::Dialog m_window;
	};
}

#endif
