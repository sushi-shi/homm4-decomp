// The document of the editor, a campaign, and what changes it: every change of a map goes through
// here, so that it can be undone and all windows learn of it.
#ifndef CAMPAIGN_DOC_H
#define CAMPAIGN_DOC_H

#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "fixed_ints.h"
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
extern char const k_text_file_extension[];

// Learns what happens to the maps of a campaign. height_changes has for each object that now stands
// at another height the new height less the old one. A vector of points has those of each level.
class t_campaign_doc_body_viewer
{
public:
	virtual void on_adv_object_moved(i32 map_id, i32 object_id);
	virtual void on_adv_object_moved(i32 map_id, i32 object_id, i32 level, t_vector_set<t_map_point_2d> const& points,
                                  std::map<i32, i32> const& height_changes);
	virtual void on_adv_object_placed(i32 map_id, i32 object_id);
	virtual void on_adv_object_placed(i32 map_id, i32 object_id, i32 level, t_vector_set<t_map_point_2d> const& points,
                                   std::map<i32, i32> const& height_changes);
	virtual void on_adv_object_removed(i32 map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos);
	virtual void on_closing();
	virtual void on_map_properties_changed(i32 map_id);
	virtual void on_moving_adv_object(i32 map_id, i32 object_id);
	virtual void on_multiple_adv_objects_placed(i32 map_id, t_vector_set<i32> const& object_ids,
                                             std::vector<t_vector_set<t_map_point_2d> > const& points,
                                             std::map<i32, i32> const&                         height_changes);
	virtual void on_multiple_adv_objects_removed(i32 map_id);
	virtual void on_num_levels_changed(i32 map_id);
	virtual void on_obstacle_area_changed(i32 map_id);
	virtual void on_redo();
	virtual void on_removing_adv_object(i32 map_id, i32 object_id);
	virtual void on_removing_multiple_adv_objects(i32 map_id, t_vector_set<i32> const& object_ids);
	virtual void on_rock_terrain_changed(i32 map_id, i32 level, t_vector_set<t_map_point_2d> const& points,
                                      t_vector_set<i32> const& object_ids);
	virtual void on_terrain_changed(i32 map_id, i32 level, t_vector_set<t_map_point_2d> const& points);
	virtual void on_terrain_changed(i32 map_id, i32 level, t_vector_set<t_map_point_2d> const& points,
                                 std::map<i32, i32> const& height_changes);
	virtual void on_undo();

protected:
	~t_campaign_doc_body_viewer()
	{
	}
};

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
};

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
	void apply_height_map(i32 map_id, i32 level, std::map<t_map_point_2d, i32> const& height_map);
	// What happens until end_change can be undone in one step.
	void                     begin_change(i32 map_id);
	bool                     can_place_object(i32 map_id, t_editor_adv_object const& object, t_level_map_point_2d const& pos) const;
	void                     edit_object(CWnd* parent, i32 map_id, i32 object_id);
	void                     end_change(i32 map_id);
	void                     erase_objects(i32 map_id, i32 level, t_vector_set<t_map_point_2d> const& points);
	void                     erase_obstacle_areas(); // of all maps
	t_editor_campaign const& get_campaign() const;
	t_campaign_doc&          get_document() const;
	void                     move_object(i32 map_id, i32 object_id, t_level_map_point_2d const& pos);
	void move_object(i32 map_id, i32 object_id, t_level_map_point_2d const& pos, i32 level,
                  std::map<t_map_point_2d, i32> const& height_map);
	// Adds to the ground that the brush will fill, or takes away from it.
	void paint_obstacle_area(i32 map_id, t_obstacle_paint_brush const* brush, bool erase, i32 level,
                          t_vector_set<t_map_point_2d> const& points);
	void paint_obstacles(t_map_window& window, i32 map_id, t_obstacle_paint_brush const& brush);
	void paint_road(i32 map_id, t_road_type type, i32 level, t_vector_set<t_map_point_2d> const& points);
	void paint_rock_terrain(i32 map_id, t_rock_terrain_type type, i32 level, t_vector_set<t_map_point_2d> const& points);
	void paint_terrain(i32 map_id, t_terrain_type type, i32 subtype, i32 level, t_vector_set<t_map_point_2d> const& points);
	i32  place_object(i32 map_id, std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos);
	i32  place_object(i32 map_id, std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos, i32 level,
                   std::map<t_map_point_2d, i32> const& height_map);
	std::auto_ptr<t_editor_adv_object> remove_object(i32 map_id, i32 object_id);
	void                               remove_viewer(t_campaign_doc_body_viewer& viewer);
	void                               set_num_levels(i32 map_id, i32 num_levels);

protected:
	t_campaign_doc_body(t_campaign_doc& document, t_editor_campaign& campaign);

	virtual bool can_redo() const = 0;
	virtual bool can_undo() const = 0;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
                                  t_edit_script_context_info const& context) = 0;
	virtual void redo() = 0;
	virtual void save_undo_state(i32 map_id, t_editor_adventure_map const& adventure_map) = 0;
	virtual void save_undo_state() = 0; // of the whole campaign
	virtual void undo() = 0;

	afx_msg void on_edit_redo();
	afx_msg void on_edit_undo();
	afx_msg void on_update_edit_redo(CCmdUI* command);
	afx_msg void on_update_edit_undo(CCmdUI* command);
	DECLARE_MESSAGE_MAP()

public:
	void edit_map_properties(CWnd* parent, i32 map_id);

private:
	t_owned_ptr<t_impl> m_impl;
};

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
	virtual void save_undo_state(i32 map_id, t_editor_adventure_map const& adventure_map);
	virtual void save_undo_state();
	virtual void undo();

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

// Learns when the maps of a campaign change their places.
class t_multi_scenario_campaign_doc_body_viewer
{
public:
	virtual void on_map_inserted(i32 map_id);
	virtual void on_map_moved(i32 map_id, i32 old_position, i32 new_position);
	virtual void on_map_properties_changed(i32 map_id);
	virtual void on_moving_map(i32 map_id, i32 old_position, i32 new_position);
	virtual void on_removing_map(i32 map_id);

protected:
	~t_multi_scenario_campaign_doc_body_viewer()
	{
	}
};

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
	i32                                     create_map();
	void                                    edit_campaign_properties(CWnd* parent);
	void                                    export_map(i32 map_id);
	t_editor_multi_scenario_campaign const& get_campaign() const;
	i32                                     import_map();
	void                                    move_map(i32 map_id, i32 new_position);
	t_editor_adventure_map                  remove_map(i32 map_id);
	void                                    remove_viewer(t_multi_scenario_campaign_doc_body_viewer& viewer);

protected:
	virtual bool can_redo() const;
	virtual bool can_undo() const;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
                                  t_edit_script_context_info const& context);
	virtual void redo();
	virtual void save_undo_state(i32 map_id, t_editor_adventure_map const& adventure_map);
	virtual void save_undo_state();
	virtual void undo();

private:
	class t_impl;
	void set_name(std::string const& name);

	t_owned_ptr<t_impl> m_impl;
};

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
	virtual BOOL OnCmdMsg(UINT nID, i32 nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo);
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
};

#endif
