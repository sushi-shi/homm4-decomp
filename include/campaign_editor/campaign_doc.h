// The document of the editor, a campaign, and what changes it: every change of a map goes through
// here, so that it can be undone and all windows learn of it.
//
// Evidence: the names of the classes are in the type information. The names of the functions are
// ours; those of the viewer follow t_map_renderer (map_renderer.h), which is told the same things.
// The functions of the body stand in the executable in the order of the alphabet, and so do the
// viewer's in its table; the names here keep to that.
#ifndef CAMPAIGN_DOC_H
#define CAMPAIGN_DOC_H

#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "adv_map_point.h"
#include "owned_ptr.h"
#include "terrain.h"
#include "terrain_type.h"
#include "vector_set.h"

class t_campaign_doc;
class t_edit_script_context_info;
class t_editor_adv_object;
class t_editor_adventure_map;
class t_editor_campaign;
class t_editor_multi_scenario_campaign;
class t_editor_single_scenario_campaign;
class t_map_window;
class t_multi_scenario_campaign_doc_body;
class t_obstacle_paint_brush;
class t_single_scenario_campaign_doc_body;

// The extension of a file with texts.
//
// Evidence: the page of the obstacle brushes reads the string of campaign_doc (0x722c40).
extern char const k_text_file_extension[];

// Learns what happens to the maps of a campaign. height_changes has for each object that now stands
// at another height the new height less the old one. A vector of points has those of each level.
class t_campaign_doc_body_viewer
{
public:
	virtual void on_adv_object_moved(int map_id, int object_id);
	virtual void on_adv_object_moved(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                 std::map<int, int> const& height_changes);
	virtual void on_adv_object_placed(int map_id, int object_id);
	virtual void on_adv_object_placed(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                  std::map<int, int> const& height_changes);
	virtual void on_adv_object_removed(int map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos);
	virtual void on_closing();
	virtual void on_map_properties_changed(int map_id);
	virtual void on_moving_adv_object(int map_id, int object_id);
	virtual void on_multiple_adv_objects_placed(int map_id, t_vector_set<int> const& object_ids,
	                                            std::vector<t_vector_set<t_map_point_2d> > const& points,
	                                            std::map<int, int> const&                         height_changes);
	virtual void on_multiple_adv_objects_removed(int map_id);
	virtual void on_num_levels_changed(int map_id);
	virtual void on_obstacle_area_changed(int map_id);
	virtual void on_redo();
	virtual void on_removing_adv_object(int map_id, int object_id);
	virtual void on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids);
	virtual void on_rock_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                     t_vector_set<int> const& object_ids);
	virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points);
	virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                std::map<int, int> const& height_changes);
	virtual void on_undo();

protected:
	~t_campaign_doc_body_viewer()
	{
	}
}; // SIZE(t_campaign_doc_body_viewer, 0x4)

class t_campaign_doc_body_visitor
{
public:
	virtual void visit(t_multi_scenario_campaign_doc_body& body);
	virtual void visit(t_multi_scenario_campaign_doc_body const& body);
	virtual void visit(t_single_scenario_campaign_doc_body& body);
	virtual void visit(t_single_scenario_campaign_doc_body const& body);

protected:
	~t_campaign_doc_body_visitor()
	{
	}
}; // SIZE(t_campaign_doc_body_visitor, 0x4)

// A map is meant by its number in the campaign, a point by its tile.
class t_campaign_doc_body : public CCmdTarget
{
public:
	class t_impl; // only the source knows it

	virtual ~t_campaign_doc_body();

	virtual void accept(t_campaign_doc_body_visitor& visitor) = 0;
	virtual void accept(t_campaign_doc_body_visitor& visitor) const = 0;
	virtual void export_text(std::ostream& stream) const = 0;
	virtual void import_text(std::istream& stream) = 0; // throw( CException* )
	virtual void save(std::streambuf& stream, std::string const& name);

	void add_viewer(t_campaign_doc_body_viewer& viewer);
	// height_map has the new heights of the corners of the tiles.
	void apply_height_map(int map_id, int level, std::map<t_map_point_2d, int> const& height_map);
	// What happens until end_change can be undone in one step.
	void                     begin_change(int map_id);
	bool                     can_place_object(int map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos) const;
	void                     edit_object(CWnd* parent, int map_id, int object_id);
	void                     end_change(int map_id);
	void                     erase_objects(int map_id, int level, t_vector_set<t_map_point_2d> const& points);
	void                     erase_obstacle_areas(); // of all maps
	t_editor_campaign const& get_campaign() const;
	t_campaign_doc&          get_document() const;
	void                     move_object(int map_id, int object_id, t_level_map_point_2d const& pos);
	void move_object(int map_id, int object_id, t_level_map_point_2d const& pos, int level,
	                 std::map<t_map_point_2d, int> const& height_map);
	// Adds to the ground that the brush will fill, or takes away from it.
	void paint_obstacle_area(int map_id, t_obstacle_paint_brush const* brush, bool erase, int level,
	                         t_vector_set<t_map_point_2d> const& points);
	void paint_obstacles(t_map_window& window, int map_id, t_obstacle_paint_brush const& brush);
	void paint_road(int map_id, t_road_type type, int level, t_vector_set<t_map_point_2d> const& points);
	void paint_rock_terrain(int map_id, t_rock_terrain_type type, int level, t_vector_set<t_map_point_2d> const& points);
	void paint_terrain(int map_id, t_terrain_type type, int subtype, int level, t_vector_set<t_map_point_2d> const& points);
	int  place_object(int map_id, std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos);
	int  place_object(int map_id, std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos, int level,
	                  std::map<t_map_point_2d, int> const& height_map);
	std::auto_ptr<t_editor_adv_object> remove_object(int map_id, int object_id);
	void                               remove_viewer(t_campaign_doc_body_viewer& viewer);
	void                               set_num_levels(int map_id, int num_levels);

protected:
	t_campaign_doc_body(t_campaign_doc& document, t_editor_campaign& campaign);

	virtual bool can_redo() const = 0;
	virtual bool can_undo() const = 0;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
	                                 t_edit_script_context_info const& context) = 0;
	virtual void redo() = 0;
	virtual void save_undo_state(int map_id, t_editor_adventure_map const& adventure_map) = 0;
	virtual void save_undo_state() = 0; // of the whole campaign
	virtual void undo() = 0;

	afx_msg void on_edit_redo();
	afx_msg void on_edit_undo();
	afx_msg void on_update_edit_redo(CCmdUI* command);
	afx_msg void on_update_edit_undo(CCmdUI* command);
	DECLARE_MESSAGE_MAP()

public:
	void edit_map_properties(CWnd* parent, int map_id);

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_campaign_doc_body, 0x20)

// The body of a document with a single map, whose number is 0.
class t_single_scenario_campaign_doc_body : public t_campaign_doc_body
{
public:
	t_single_scenario_campaign_doc_body(t_campaign_doc& document, t_editor_single_scenario_campaign& campaign);
	virtual ~t_single_scenario_campaign_doc_body();

	virtual void accept(t_campaign_doc_body_visitor& visitor);
	virtual void accept(t_campaign_doc_body_visitor& visitor) const;
	virtual void export_text(std::ostream& stream) const;
	virtual void import_text(std::istream& stream);
	virtual void save(std::streambuf& stream, std::string const& name);

protected:
	virtual bool can_redo() const;
	virtual bool can_undo() const;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
	                                 t_edit_script_context_info const& context);
	virtual void redo();
	virtual void save_undo_state(int map_id, t_editor_adventure_map const& adventure_map);
	virtual void save_undo_state();
	virtual void undo();

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_single_scenario_campaign_doc_body, 0x24)

// Learns when the maps of a campaign change their places.
//
// Evidence: the window of a campaign has one function for on_map_properties_changed in both tables,
// so this one has the name of the other viewer's.
class t_multi_scenario_campaign_doc_body_viewer
{
public:
	virtual void on_map_inserted(int map_id);
	virtual void on_map_moved(int map_id, int old_position, int new_position);
	virtual void on_map_properties_changed(int map_id);
	virtual void on_moving_map(int map_id, int old_position, int new_position);
	virtual void on_removing_map(int map_id);

protected:
	~t_multi_scenario_campaign_doc_body_viewer()
	{
	}
}; // SIZE(t_multi_scenario_campaign_doc_body_viewer, 0x4)

// The body of a document with several maps.
class t_multi_scenario_campaign_doc_body : public t_campaign_doc_body
{
public:
	t_multi_scenario_campaign_doc_body(t_campaign_doc& document, t_editor_multi_scenario_campaign& campaign);
	virtual ~t_multi_scenario_campaign_doc_body();

	virtual void accept(t_campaign_doc_body_visitor& visitor);
	virtual void accept(t_campaign_doc_body_visitor& visitor) const;
	virtual void export_text(std::ostream& stream) const;
	virtual void import_text(std::istream& stream);
	virtual void save(std::streambuf& stream, std::string const& name);

	void add_viewer(t_multi_scenario_campaign_doc_body_viewer& viewer);
	// The functions that add a map ask for it, and return its number, or k_no_map.
	int                                     create_map();
	void                                    edit_campaign_properties(CWnd* parent);
	void                                    export_map(int map_id);
	t_editor_multi_scenario_campaign const& get_campaign() const;
	int                                     import_map();
	void                                    move_map(int map_id, int new_position);
	t_editor_adventure_map                  remove_map(int map_id);
	void                                    remove_viewer(t_multi_scenario_campaign_doc_body_viewer& viewer);

protected:
	virtual bool can_redo() const;
	virtual bool can_undo() const;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
	                                 t_edit_script_context_info const& context);
	virtual void redo();
	virtual void save_undo_state(int map_id, t_editor_adventure_map const& adventure_map);
	virtual void save_undo_state();
	virtual void undo();

private:
	class t_impl;
	void set_name(std::string const& name);

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_multi_scenario_campaign_doc_body, 0x24)

class t_campaign_doc : public CDocument
{
public:
	t_campaign_doc();
	virtual ~t_campaign_doc();

	t_campaign_doc_body& get_body() const
	{
		return *m_body;
	}
	t_editor_campaign const& get_campaign() const
	{
		return *m_campaign;
	}

	virtual void DeleteContents();
	virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
	virtual BOOL OnNewDocument();
	virtual void ReportSaveLoadException(LPCTSTR lpszPathName, CException* e, BOOL bSaving, UINT nIDPDefault);
	virtual void Serialize(CArchive& ar);

protected:
	afx_msg void on_file_export_text();
	afx_msg void on_file_import_text();
	DECLARE_DYNAMIC(t_campaign_doc)
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_editor_campaign>   m_campaign;
	t_owned_ptr<t_campaign_doc_body> m_body;
}; // SIZE(t_campaign_doc, 0x58)

#endif
