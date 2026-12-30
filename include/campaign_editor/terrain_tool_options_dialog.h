// The options of the three tools that lay ground: the kind of terrain, of road or of rocks, and
// the size of the brush. The three dialogs share a resource and nearly all of their code.
#ifndef TERRAIN_TOOL_OPTIONS_DIALOG_H
#define TERRAIN_TOOL_OPTIONS_DIALOG_H

#include "fixed_ints.h"
#include "owned_ptr.h"
#include "terrain.h"

class t_road_tool_options_dialog;
class t_rock_terrain_tool_options_dialog;
class t_terrain_tool_options_dialog;

class t_terrain_tool_options_dialog_client
{
public:
	virtual void on_terrain_type_changed(t_terrain_tool_options_dialog& dialog, t_terrain_type type,
                                      i32 subtype);
	virtual void on_brush_size_changed(t_terrain_tool_options_dialog& dialog, i32 size);

protected:
	~t_terrain_tool_options_dialog_client()
	{
	}
};

class t_terrain_tool_options_dialog : public CDialog
{
public:
	t_terrain_tool_options_dialog(CWnd* parent, t_terrain_tool_options_dialog_client& client,
                               t_terrain_type type, i32 subtype, i32 brush_size);

	CSize get_size() const;
	void  set_brush_size(i32 size);
	void  set_terrain_type(t_terrain_type type, i32 subtype);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	// Enter and Escape leave the tool window open.
	virtual void OnOK();
	virtual void OnCancel();

	afx_msg void on_brush_size_clicked();
	afx_msg void on_type_selected();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

class t_road_tool_options_dialog_client
{
public:
	virtual void on_road_type_changed(t_road_tool_options_dialog& dialog, t_road_type type);
	virtual void on_brush_size_changed(t_road_tool_options_dialog& dialog, i32 size);

protected:
	~t_road_tool_options_dialog_client()
	{
	}
};

class t_road_tool_options_dialog : public CDialog
{
public:
	t_road_tool_options_dialog(CWnd* parent, t_road_tool_options_dialog_client& client, t_road_type type,
                            i32 brush_size);

	CSize get_size() const;
	void  set_brush_size(i32 size);
	void  set_road_type(t_road_type type);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	// Enter and Escape leave the tool window open.
	virtual void OnOK();
	virtual void OnCancel();

	afx_msg void on_brush_size_clicked();
	afx_msg void on_type_selected();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

class t_rock_terrain_tool_options_dialog_client
{
public:
	virtual void on_rock_terrain_type_changed(t_rock_terrain_tool_options_dialog& dialog,
                                           t_rock_terrain_type                 type);
	virtual void on_brush_size_changed(t_rock_terrain_tool_options_dialog& dialog, i32 size);

protected:
	~t_rock_terrain_tool_options_dialog_client()
	{
	}
};

class t_rock_terrain_tool_options_dialog : public CDialog
{
public:
	t_rock_terrain_tool_options_dialog(CWnd* parent, t_rock_terrain_tool_options_dialog_client& client,
                                    t_rock_terrain_type type, i32 brush_size);

	CSize get_size() const;
	void  set_brush_size(i32 size);
	void  set_rock_terrain_type(t_rock_terrain_type type);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	// Enter and Escape leave the tool window open.
	virtual void OnOK();
	virtual void OnCancel();

	afx_msg void on_brush_size_clicked();
	afx_msg void on_type_selected();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

#endif
