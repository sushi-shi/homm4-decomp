// A control bar that is filled by a window of its own, docked at the border of the main window or
// floating. The main frame puts the palettes and the options of the tools into such frames.
//
// Evidence: the name of the class is in the type information, all other names are ours.
#ifndef DOCKING_FRAME_H
#define DOCKING_FRAME_H

#include "objective_toolkit.h"
#include "shared_ptr.h"

class t_docking_frame : public SECControlBar
{
public:
	// throws t_constructor_failure<t_docking_frame>
	t_docking_frame(CWnd* parent, char const* window_name, UINT id);
	virtual ~t_docking_frame();

	CWnd* get_client() const
	{
		return m_client.get();
	}
	void set_client(t_shared_ptr<CWnd> client);

protected:
	virtual BOOL PreTranslateMessage(MSG* message);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	t_shared_ptr<CWnd> m_client;
}; // SIZE(t_docking_frame, 0x140)

#endif
