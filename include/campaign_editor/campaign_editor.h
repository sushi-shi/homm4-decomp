// The application object of the editor.
#ifndef CAMPAIGN_EDITOR_H
#define CAMPAIGN_EDITOR_H

#include <string>

#include "fixed_ints.h"
#include "owned_ptr.h"

class t_main_frame;

class t_campaign_editor_app : public CWinApp
{
public:
	t_campaign_editor_app();

	t_main_frame* get_main_frame() const
	{
		return m_main_frame.get();
	}

	virtual BOOL InitInstance();
	virtual BOOL OnIdle(LONG lCount);
	virtual i32  Run();

protected:
	afx_msg void on_help_about_campaign_editor();
	afx_msg void on_help_contents();
	DECLARE_MESSAGE_MAP()

private:
	std::string               m_directory;
	t_owned_ptr<t_main_frame> m_main_frame;
};

extern t_campaign_editor_app g_app;

#endif
