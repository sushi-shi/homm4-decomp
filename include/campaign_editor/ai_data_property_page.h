// The page of the properties of an army, a hero or a town that says how important the object is to
// the computer's players.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef AI_DATA_PROPERTY_PAGE_H
#define AI_DATA_PROPERTY_PAGE_H

#include "ai_importance.h"
#include "dialog_template_data.h"
#include "handler.h"

class t_ai_data_property_page : public CPropertyPage
{
public:
	// The handler is called with the new importance if the user changed it.
	t_ai_data_property_page(t_ai_importance importance, t_handler_1<t_ai_importance> handler);

	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	t_dialog_template            m_dialog_template;
	t_ai_importance              m_importance;
	CComboBox                    m_importance_box;
	bool                         m_modified;
	t_handler_1<t_ai_importance> m_handler;
}; // SIZE(t_ai_data_property_page, 0xd8)

#endif
