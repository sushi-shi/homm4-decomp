// The same frame around a window as t_docking_frame, for a client area that keeps its size.
//
// Evidence: the name of the class is in the type information, all other names are ours.
#ifndef FIXED_SIZE_DOCKING_FRAME_H
#define FIXED_SIZE_DOCKING_FRAME_H

#include "fixed_size_control_bar.h"
#include "shared_ptr.h"

class t_fixed_size_docking_frame : public t_fixed_size_control_bar
{
public:
	// throws t_constructor_failure<t_fixed_size_docking_frame>
	t_fixed_size_docking_frame(CWnd* parent, char const* window_name, UINT id, CSize const& size);
	virtual ~t_fixed_size_docking_frame();

	void clear_client()
	{
		set_client(NULL);
	}
	t_shared_ptr<CWnd> const& get_client() const
	{
		return m_client;
	}
	void set_client(t_shared_ptr<CWnd> client);

protected:
	virtual BOOL PreTranslateMessage(MSG* message);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	t_shared_ptr<CWnd> m_client;
}; // SIZE(t_fixed_size_docking_frame, 0x148)

#endif
