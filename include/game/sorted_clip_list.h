// A region of the screen as a list of rectangles, which a tree of areas helps to search.
//
// Each node of the tree knows the rectangles that lie in its area but not in the area of
// one of its four children.
#ifndef SORTED_CLIP_LIST_H
#define SORTED_CLIP_LIST_H

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "rect_list_cache.h"
#include "screen_rect.h"

#include <list>
#include <vector>

// The root stands alone, the other nodes in one list. The four children of a node stand together,
// and all that lies below the first child comes before what lies below the second:
//
//                                    root
//                 +-----------+-------+-------+-----------+
//      child      top_left    top_right   bottom_left     bottom_right
//                 0           1               2           3
//      below it
//      2 levels   4 .. 7      8 .. 11     12 .. 15        16 .. 19
//      3 levels   4 .. 23     24 .. 43    44 .. 63        64 .. 83
struct t_quadtree_node
{
	t_screen_rect                                 area;
	i16                                         top_left; // the children, as indices in the list of nodes
	i16                                         top_right;
	i16                                         bottom_left;
	i16                                         bottom_right;
	std::list<std::list<t_screen_rect>::iterator> rects;
};

class t_sorted_clip_list
{
public:
	t_sorted_clip_list();
	t_sorted_clip_list(i32 levels, t_screen_rect area);
	~t_sorted_clip_list();

	void clear(t_screen_rect const& rect);
	void insert(t_screen_rect const& rect, bool);
	void insert(std::list<t_screen_rect> const& rects, bool);
	void intersect(t_screen_rect const& rect);
	void intersect(t_screen_rect const& rect, std::list<t_screen_rect>& result);
	void offset(t_screen_point const& distance);
	bool preallocate_quadtree_nodes(i32 levels, t_screen_rect area);
	bool preallocate_quadtree_nodes(t_screen_rect area);
	void remove(t_screen_rect const& rect);
	void verify_tree();

protected:
	void             add_rect(t_quadtree_node& node, t_screen_rect& rect);
	bool             assign_nodes(t_quadtree_node* node, i32& next, i32 level);
	bool             calcuate_quadtree_child_area(t_screen_rect& top_left, t_screen_rect& top_right, t_screen_rect& bottom_left,
                                               t_screen_rect& bottom_right, t_screen_rect& area);
	void             check_m_rects();
	t_quadtree_node* find_insert_node(t_quadtree_node& node, t_screen_rect& rect, i32 level);
	void             insert_rect(t_quadtree_node& node, t_screen_rect& rect, std::list<t_screen_rect>& pieces, bool& is_visible);
	void insert_rect_into_tree(t_quadtree_node& node, t_screen_rect& rect, std::list<t_screen_rect>& pieces, i32 level,
                            bool& is_visible);
	void intersect(t_quadtree_node& node, t_screen_rect const& rect, std::list<t_screen_rect>& result, i32 level);
	void intersect_rect(t_quadtree_node& node, t_screen_rect const& rect, std::list<t_screen_rect>& result);
	void merge_rects_with(t_screen_rect& rect, std::list<t_screen_rect>& rects);
	void resort_all();
	bool split_rect(t_screen_rect& hole, t_screen_rect& rect, std::list<t_screen_rect>& pieces);
	void split_rect(t_quadtree_node& node, t_screen_rect& hole, std::list<t_screen_rect>& pieces);
	void split_tree_against_rect(t_quadtree_node& node, t_screen_rect& hole, std::list<t_screen_rect>& pieces, i32 level);

	t_screen_rect                    m_unknown_0; // Unused
	t_counted_ptr<t_rect_list_cache> m_free_rect_list;
	u32                     m_intersect_limit; // a larger area is not searched with the tree
	u32                     m_insert_limit;
	t_quadtree_node                  m_root;
	std::vector<t_quadtree_node>     m_nodes; // all but the root
	i32                              m_node_count;
	std::list<t_screen_rect>         m_rects;
	u32                     m_remove_limit;
	std::list<t_screen_rect>         m_new_rects; // only used during a change
	i32                              m_level_count;
};

#endif
