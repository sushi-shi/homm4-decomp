// The dialogs that ask for the size of a new map: of one more map in a campaign, and of a new
// campaign, which can have several maps.
#ifndef NEW_CAMPAIGN_DIALOG_H
#define NEW_CAMPAIGN_DIALOG_H

#include <string>

#include "fixed_ints.h"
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
	t_new_map_dialog_base(UINT id, std::string const& table, CWnd* parent, t_new_map_options& options);

	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();

private:
	t_dialog_template  m_dialog_template;
	t_new_map_options& m_options;
	CButton            m_two_level_button;
	i32                m_size; // DDX_Radio indexes the four sizes in t_map_size order
};

class t_new_map_dialog : public t_new_map_dialog_base
{
public:
	t_new_map_dialog(CWnd* parent, t_new_map_options& options);
};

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
	i32                     m_multi_scenario;
};

#endif
