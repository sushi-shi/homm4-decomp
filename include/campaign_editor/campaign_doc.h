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

#include "adv_map_point.h"
#include "owned_ptr.h"
#include "terrain.h"
#include "terrain_type.h"
#include "vector_set.h"

class t_edit_script_context_info;
class t_editor_adv_object;
class t_editor_adventure_map;
class t_editor_campaign;
class t_map_window;
class t_multi_scenario_campaign_doc_body;
class t_obstacle_paint_brush;
class t_single_scenario_campaign_doc_body;

// Learns what happens to the maps of a campaign. height_changes has for each object that now stands
// at another height the new height less the old one.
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
	                                            t_vector_set<t_map_point_2d> const& points,
	                                            std::map<int, int> const&           height_changes);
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
	void                     edit_map_properties(CWnd* parent, int map_id);
	void                     edit_object(CWnd* parent, int map_id, int object_id);
	void                     end_change(int map_id);
	void                     erase_objects(int map_id, int level, t_vector_set<t_map_point_2d> const& points);
	void                     erase_obstacle_areas(); // of all maps
	t_editor_campaign const& get_campaign() const;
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
	virtual bool can_redo() const = 0;
	virtual bool can_undo() const = 0;
	virtual bool edit_map_properties(CWnd* parent, t_editor_adventure_map& adventure_map,
	                                 t_edit_script_context_info const& context) = 0;
	virtual void redo() = 0;
	virtual void save_undo_state() = 0; // of the whole campaign
	virtual void save_undo_state(int map_id, t_editor_adventure_map const& adventure_map) = 0;
	virtual void undo() = 0;

	afx_msg void on_edit_redo();
	afx_msg void on_edit_undo();
	afx_msg void on_update_edit_redo(CCmdUI* command);
	afx_msg void on_update_edit_undo(CCmdUI* command);
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_campaign_doc_body, 0x20)

#endif
