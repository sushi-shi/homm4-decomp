// The dialogs that ask for the size of a new map: of one more map in a campaign, and of a new
// campaign, which can have several maps.
//
// Evidence: the three classes are in the type information. The names of the members and of the two
// structures are ours, and so is the name of the file.
#ifndef NEW_CAMPAIGN_DIALOG_H
#define NEW_CAMPAIGN_DIALOG_H

#include <string>

#include "dialog_template_data.h"
#include "map_size.h"

struct t_new_map_options
{
	t_map_size m_size;
	bool       m_two_level;
};

struct t_new_campaign_options : public t_new_map_options
{
	bool m_multi_scenario;
};

class t_new_map_dialog_base : public CDialog
{
protected:
	t_new_map_dialog_base(UINT id, std::string const& table, CWnd* parent, t_new_map_options& options)
		: m_options(options)
	{
		create_dialog_template(id, table, m_template);
		InitModalIndirect(m_template.get(), parent);
	}

	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	t_dialog_template  m_template;
	t_new_map_options& m_options;
	CButton            m_two_level_button;
	int                m_size; // DDX_Radio indexes the four sizes in t_map_size order
}; // SIZE(t_new_map_dialog_base, 0xa4)

class t_new_map_dialog : public t_new_map_dialog_base
{
public:
	t_new_map_dialog(CWnd* parent, t_new_map_options& options);
}; // SIZE(t_new_map_dialog, 0xa4)

class t_new_campaign_dialog : public t_new_map_dialog_base
{
public:
	t_new_campaign_dialog(CWnd* parent, t_new_campaign_options& options);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	t_new_campaign_options& m_options;
	int                     m_multi_scenario;
}; // SIZE(t_new_campaign_dialog, 0xac)

#endif
