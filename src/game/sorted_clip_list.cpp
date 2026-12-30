#include "precompiled.h"

#include "sorted_clip_list.h"

#include "debug_message.h"

#include <assert.h>
#include <math.h>

int const   k_max_level_count = 4;
DATA_AT(0x009946f8)
float const k_intersect_limit = 0.75f; // as a part of the whole area
DATA_AT(0x009946fc)
float const k_insert_limit = 0.75f;
DATA_AT(0x00994700)
float const k_remove_limit = 0.75f;
int const   k_min_tree_size = 20; // fewer rectangles are not searched with the tree

namespace
{
	DATA_AT(0x00a81d84)
	bool g_enable_flag = true;
}

// Dead in retail (never read).
DATA_AT(0x00ac7060)
int g_node_searched = 0;
DATA_AT(0x00ac7064)
int g_rects_seached = 0;

int calcualte_quadtree_size(int levels)
{
	int size = 0;

	for (int i = 1; i <= levels; i++)
		size += pow(4.0, i);
	return size;
}

VA(0x00858100, 0x184)
t_sorted_clip_list::t_sorted_clip_list()
{
	m_free_rect_list = get_global_free_rect_list();
	m_nodes.resize(0);
	m_level_count = 0;
	m_node_count = 0;
	m_intersect_limit = 0;
	m_insert_limit = 0;
	m_remove_limit = 0;
}

// Dead in retail (never called).
t_sorted_clip_list::t_sorted_clip_list(int levels, t_screen_rect area)
{
	m_free_rect_list = get_global_free_rect_list();
	m_nodes.resize(0);
	m_level_count = 0;
	m_node_count = 0;
	m_intersect_limit = 0;
	m_insert_limit = 0;
	m_remove_limit = 0;
	preallocate_quadtree_nodes(levels, area);
}

VA(0x008582e0, 0x157)
t_sorted_clip_list::~t_sorted_clip_list()
{
	m_free_rect_list->clear_rect_list(m_rects);
	m_free_rect_list->clear_rect_list(m_new_rects);
	m_free_rect_list = NULL;
}

VA(0x00858440, 0x7a)
bool t_sorted_clip_list::preallocate_quadtree_nodes(t_screen_rect area)
{
	int height = area.height();
	int width = area.width();
	int rows = height / 50;
	int columns = width / 50;
	int levels = sqrt((double(rows) + columns) * 0.5);

	return preallocate_quadtree_nodes(levels, area);
}

VA(0x008584c0, 0x27d)
bool t_sorted_clip_list::preallocate_quadtree_nodes(int levels, t_screen_rect area)
{
	if (levels > k_max_level_count)
		levels = k_max_level_count;

	int count = calcualte_quadtree_size(levels);

	m_node_count = count;
	m_level_count = levels;
	m_nodes.reserve(m_node_count);
	m_nodes.resize(m_node_count);
	m_root.area = area;

	int next = 0;
	int level = 0;

	bool result = assign_nodes(&m_root, next, level);

	if (!result)
	{
		assert(false);
		return false;
	}

	clear(area);
	m_intersect_limit = float(area.width()) * area.height() * k_intersect_limit;
	m_insert_limit = float(area.width()) * area.height() * k_insert_limit;
	m_remove_limit = float(area.width()) * area.height() * k_remove_limit;
	return true;
}

VA(0x00858740, 0x11b)
bool t_sorted_clip_list::assign_nodes(t_quadtree_node* node, int& next, int level)
{
	level++;
	if (level > m_level_count)
		return true;
	node->top_left = next++;
	node->top_right = next++;
	node->bottom_left = next++;
	node->bottom_right = next++;

	bool result = calcuate_quadtree_child_area(m_nodes[node->top_left].area, m_nodes[node->top_right].area,
	                                             m_nodes[node->bottom_left].area, m_nodes[node->bottom_right].area, node->area);

	if (!result)
		return false;
	if (!assign_nodes(&m_nodes[node->top_left], next, level))
		return false;
	if (!assign_nodes(&m_nodes[node->top_right], next, level))
		return false;
	if (!assign_nodes(&m_nodes[node->bottom_left], next, level))
		return false;
	if (!assign_nodes(&m_nodes[node->bottom_right], next, level))
		return false;
	return true;
}

// Retail bug: the right and the bottom edge of a rectangle lie outside, so the areas do not touch,
// and a rectangle that covers one of the lines between them belongs to no child.
//
//      left        + width - 1   + width        right
//        |                   |   |                |
//        +-------------------+   +----------------+   top
//        |      top_left     |   |    top_right   |
//        +-------------------+   +----------------+   + height - 1
//        +-------------------+   +----------------+   + height
//        |    bottom_left    |   |  bottom_right  |
//        +-------------------+   +----------------+   bottom
//
// The column of pixels at width - 1 and the row at height - 1 lie in no child.
VA(0x00858860, 0xa5)
bool t_sorted_clip_list::calcuate_quadtree_child_area(t_screen_rect& top_left, t_screen_rect& top_right,
                                                      t_screen_rect& bottom_left, t_screen_rect& bottom_right,
                                                      t_screen_rect& area)
{
	int width = area.width() / 2;
	int height = area.height() / 2;

	top_left.top = area.top;
	top_left.left = area.left;
	top_left.bottom = area.top + height - 1;
	top_left.right = area.left + width - 1;
	top_right.top = area.top;
	top_right.left = area.left + width;
	top_right.bottom = area.top + height - 1;
	top_right.right = area.right;
	bottom_left.top = area.top + height;
	bottom_left.left = area.left;
	bottom_left.bottom = area.bottom;
	bottom_left.right = area.left + width - 1;
	bottom_right.top = area.top + height;
	bottom_right.left = area.left + width;
	bottom_right.bottom = area.bottom;
	bottom_right.right = area.right;
	return true;
}

VA(0x00858910, 0x288)
void t_sorted_clip_list::intersect(t_screen_rect const& rect, std::list<t_screen_rect>& result)
{
	if ((rect.width() * rect.height() > m_intersect_limit || m_rects.size() < k_min_tree_size) && g_enable_flag)
	{
		t_screen_rect                      bounds = rect;
		std::list<t_screen_rect>::iterator position = m_rects.begin();
		t_screen_rect                      overlap;

		m_free_rect_list->clear_rect_list(m_new_rects);
		while (position != m_rects.end())
		{
			if (::intersect(*position, bounds) == true)
			{
				overlap = intersection(bounds, *position);
				if (overlap.width() < 0 || overlap.height() < 0)
				{
					position++;
					continue;
				}
				m_free_rect_list->push_back_use_free_list(m_new_rects, overlap);
			}
			position++;
		}
		position = m_new_rects.begin();
		while (position != m_new_rects.end())
		{
			result.push_back(*position);
			position++;
		}
		m_free_rect_list->clear_rect_list(m_new_rects);
	}
	else
	{
		int level = 0;

		intersect(m_root, rect, result, level);
	}
}

// Adds a rectangle to the region so that no two rectangles overlap: one that already covers it
// makes the call do nothing, those it covers are dropped, and those it overlaps are replaced by
// the pieces that stick out, which are then joined to it where they share an edge. A large
// rectangle or a short list is handled by a walk through the whole list, after which the tree
// is sorted anew; otherwise the tree finds the neighbours, and the rectangle and the pieces are
// put into their nodes one by one, empty ones left out. The second argument is not used.
VA(0x00858ba0, 0x53a)
void t_sorted_clip_list::insert(t_screen_rect const& rect, bool)
{
	bool          is_visible = true;
	int           level = 0;
	t_screen_rect new_rect = rect;

	m_free_rect_list->clear_rect_list(m_new_rects);
	if ((rect.width() * rect.height() > m_insert_limit || m_rects.size() < k_min_tree_size) && g_enable_flag)
	{
		std::list<t_screen_rect>::iterator position = m_rects.begin();
		std::list<t_screen_rect>::iterator next;

		while (position != m_rects.end())
		{
			next = position;
			next++;
			if (!::intersect(new_rect, *position))
			{
				position = next;
				continue;
			}
			if ((*position).contains(new_rect))
				return;
			if (new_rect.contains(*position) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, position);
				position = next;
				continue;
			}
			if (split_rect(new_rect, *position, m_new_rects) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, position);
				position = next;
				continue;
			}
			position = next;
		}
		merge_rects_with(new_rect, m_new_rects);
		m_free_rect_list->push_back_use_free_list(m_rects, new_rect);
		m_rects.splice(m_rects.begin(), m_new_rects, m_new_rects.begin(), m_new_rects.end());
		resort_all();
	}
	else
	{
		t_quadtree_node* node;

		insert_rect_into_tree(m_root, new_rect, m_new_rects, level, is_visible);
		if (is_visible)
		{
			merge_rects_with(new_rect, m_new_rects);
			if (m_new_rects.size() != 0)
			{
				std::list<t_screen_rect>::iterator position;

				for (position = m_new_rects.begin(); position != m_new_rects.end(); position++)
				{
					if ((*position).width() > 0 && (*position).height() > 0)
					{
						node = find_insert_node(m_root, *position, level);
						add_rect(*node, *position);
					}
				}
			}
			if (is_visible && new_rect.width() > 0 && new_rect.height() > 0)
			{
				node = find_insert_node(m_root, new_rect, level);
				add_rect(*node, new_rect);
			}
		}
		m_free_rect_list->clear_rect_list(m_new_rects);
	}
}

// Dead in retail (never called).
void t_sorted_clip_list::insert(std::list<t_screen_rect> const& rects, bool unused)
{
	std::list<t_screen_rect>::const_iterator position = rects.begin();

	while (position != rects.end())
		insert(*position++, unused);
}

// Retail bug: rectangles that lie outside only in part are clipped if the tree is used, and
// stay as they are if not.
VA(0x00859140, 0x1f9)
void t_sorted_clip_list::intersect(t_screen_rect const& rect)
{
	int           level = 0;
	t_screen_rect bounds = rect;

	if ((rect.width() * rect.height() > m_intersect_limit || m_rects.size() < k_min_tree_size) && g_enable_flag)
	{
		std::list<t_screen_rect>::iterator position = m_rects.begin();
		std::list<t_screen_rect>::iterator next;

		m_free_rect_list->clear_rect_list(m_new_rects);
		while (position != m_rects.end())
		{
			next = position;
			next++;
			if (!::intersect(bounds, *position))
				m_free_rect_list->add_to_free_list(m_rects, position);
			position = next;
		}
		resort_all();
	}
	else
	{
		intersect(m_root, rect, m_new_rects, level);
		m_free_rect_list->clear_rect_list(m_rects);
		m_rects.swap(m_new_rects);
		resort_all();
		check_m_rects();
	}
}

// Evidence: the debug build took the sizes of m_rects and m_new_rects into two locals in front of
// the last loop; Complete's code compares directly.
VA(0x00859340, 0x3fe)
void t_sorted_clip_list::remove(t_screen_rect const& rect)
{
	bool          is_visible = true; // Dead in retail (never read).
	int           level = 0;
	t_screen_rect hole = rect;

	m_free_rect_list->clear_rect_list(m_new_rects);
	if ((rect.width() * rect.height() > m_remove_limit || m_rects.size() < k_min_tree_size) && g_enable_flag)
	{
		std::list<t_screen_rect>::iterator position = m_rects.begin();
		std::list<t_screen_rect>::iterator next;

		m_free_rect_list->clear_rect_list(m_new_rects);
		while (position != m_rects.end())
		{
			next = position;
			next++;
			if (!::intersect(hole, *position))
			{
				position = next;
				continue;
			}
			if (split_rect(hole, *position, m_new_rects) == true)
				m_free_rect_list->add_to_free_list(m_rects, position);
			position = next;
		}
		m_rects.splice(m_rects.begin(), m_new_rects, m_new_rects.begin(), m_new_rects.end());
		resort_all();
		m_free_rect_list->clear_rect_list(m_new_rects);
	}
	else
	{
		split_tree_against_rect(m_root, hole, m_new_rects, level);
		if (m_new_rects.size() != 0)
		{
			std::list<t_screen_rect>::iterator position;

			for (position = m_new_rects.begin(); position != m_new_rects.end(); position++)
			{
				if ((*position).width() > 0 && (*position).height() > 0)
				{
					t_quadtree_node* node = find_insert_node(m_root, *position, level);

					add_rect(*node, *position);
				}
			}
		}
		m_free_rect_list->clear_rect_list(m_new_rects);
	}
}

bool quadnode_intersect_with_rect(t_quadtree_node& node, t_screen_rect& rect)
{
	if (node.area.left < rect.right && rect.left < node.area.right && node.area.top < rect.bottom
	    && rect.top < node.area.bottom)
		return true;
	return false;
}

inline void t_sorted_clip_list::intersect(t_quadtree_node& node, t_screen_rect const& rect, std::list<t_screen_rect>& result,
                                          int level)
{
	intersect_rect(node, rect, result);
	level++;
	if (level > m_level_count)
		return;
	if (m_nodes[node.top_left].area.contains(rect) == true)
		intersect(m_nodes[node.top_left], rect, result, level);
	else if (m_nodes[node.top_right].area.contains(rect) == true)
		intersect(m_nodes[node.top_right], rect, result, level);
	else if (m_nodes[node.bottom_left].area.contains(rect) == true)
		intersect(m_nodes[node.bottom_left], rect, result, level);
	else if (m_nodes[node.bottom_right].area.contains(rect) == true)
		intersect(m_nodes[node.bottom_right], rect, result, level);
	else
	{
		if (::intersect(m_nodes[node.top_left].area, rect) == true)
			intersect(m_nodes[node.top_left], rect, result, level);
		if (::intersect(m_nodes[node.top_right].area, rect) == true)
			intersect(m_nodes[node.top_right], rect, result, level);
		if (::intersect(m_nodes[node.bottom_left].area, rect) == true)
			intersect(m_nodes[node.bottom_left], rect, result, level);
		if (::intersect(m_nodes[node.bottom_right].area, rect) == true)
			intersect(m_nodes[node.bottom_right], rect, result, level);
	}
}

// Goes once through the others and joins each one to the rectangle that has an
// edge in common with it.
inline void t_sorted_clip_list::merge_rects_with(t_screen_rect& rect, std::list<t_screen_rect>& rects)
{
	if (rects.empty())
		return;

	std::list<t_screen_rect>::iterator position = rects.begin();
	std::list<t_screen_rect>::iterator next;
	t_screen_rect                      other;

	while (true)
	{
		while (position != rects.end())
		{
			other = *position;
			if (rect.left == other.left && rect.right == other.right)
			{
				if (rect.bottom == other.top)
				{
					rect.bottom = other.bottom;
					break;
				}
				if (rect.top == other.bottom)
				{
					rect.top = other.top;
					break;
				}
			}
			if (rect.top == other.top && rect.bottom == other.bottom)
			{
				if (rect.right == other.left)
				{
					rect.right = other.right;
					break;
				}
				if (rect.left == other.right)
				{
					rect.left = other.left;
					break;
				}
			}
			position++;
		}
		if (position != rects.end())
		{
			next = position;
			next++;
			m_free_rect_list->add_to_free_list(rects, position);
			position = next;
		}
		else
			break;
	}
}

inline void t_sorted_clip_list::add_rect(t_quadtree_node& node, t_screen_rect& rect)
{
	m_free_rect_list->push_back_use_free_list(m_rects, rect);
	node.rects.push_back(--m_rects.end());
}

inline void t_sorted_clip_list::intersect_rect(t_quadtree_node& node, t_screen_rect const& rect,
                                               std::list<t_screen_rect>& result)
{
	if (node.rects.empty())
		return;

	std::list<std::list<t_screen_rect>::iterator>::iterator position = node.rects.begin();
	t_screen_rect                                           overlap;

	while (position != node.rects.end())
	{
		if (::intersect(rect, **position) == true)
		{
			g_rects_seached++;
			overlap = intersection(rect, **position);
			if (overlap.width() > 0 && overlap.height() > 0)
				result.push_back(overlap);
		}
		position++;
	}
}

inline void t_sorted_clip_list::insert_rect_into_tree(t_quadtree_node& node, t_screen_rect& rect,
                                                      std::list<t_screen_rect>& pieces, int level, bool& is_visible)
{
	insert_rect(node, rect, pieces, is_visible);
	if (!is_visible)
		return;
	level++;
	if (level > m_level_count)
		return;
	if (quadnode_intersect_with_rect(m_nodes[node.top_left], rect) == true)
		insert_rect_into_tree(m_nodes[node.top_left], rect, pieces, level, is_visible);
	if (quadnode_intersect_with_rect(m_nodes[node.top_right], rect) == true)
		insert_rect_into_tree(m_nodes[node.top_right], rect, pieces, level, is_visible);
	if (quadnode_intersect_with_rect(m_nodes[node.bottom_left], rect) == true)
		insert_rect_into_tree(m_nodes[node.bottom_left], rect, pieces, level, is_visible);
	if (quadnode_intersect_with_rect(m_nodes[node.bottom_right], rect) == true)
		insert_rect_into_tree(m_nodes[node.bottom_right], rect, pieces, level, is_visible);
}

inline void t_sorted_clip_list::insert_rect(t_quadtree_node& node, t_screen_rect& rect, std::list<t_screen_rect>& pieces,
                                            bool& is_visible)
{
	if (node.rects.empty())
		return;

	std::list<std::list<t_screen_rect>::iterator>::iterator position = node.rects.begin();

	while (position != node.rects.end())
	{
		if (::intersect(rect, **position) == true)
		{
			if ((**position).contains(rect))
			{
				is_visible = false;
				return;
			}
			if (rect.contains(**position) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, *position);
				position = node.rects.erase(position);
				check_m_rects();
				continue;
			}
			if (split_rect(rect, **position, pieces) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, *position);
				position = node.rects.erase(position);
				check_m_rects();
				continue;
			}
		}
		position++;
	}
}

inline void t_sorted_clip_list::check_m_rects()
{
}

// Adds what is left of the rectangle to the list. Returns false if there is no overlap.
//
//      rect    +---------------------+
//              |          1          |
//              +-----+---------+-----+
//              |  2  | overlap |  3  |
//              +-----+---------+-----+
//              |          4          |
//              +---------------------+
//
// The pieces are added in this order, those without pixels are left out.
inline bool t_sorted_clip_list::split_rect(t_screen_rect& hole, t_screen_rect& rect, std::list<t_screen_rect>& pieces)
{
	t_screen_rect overlap;
	t_screen_rect piece;

	overlap = intersection(hole, rect);
	if (overlap.width() < 0 || overlap.height() < 0)
		return false;

	// Above, to the left, to the right and below.
	piece = rect;
	piece.bottom = overlap.top;
	if (piece.height() > 0)
		m_free_rect_list->push_back_use_free_list(pieces, piece);
	piece.right = overlap.left;
	piece.top = overlap.top;
	piece.bottom = overlap.bottom;
	if (piece.width() > 0)
		m_free_rect_list->push_back_use_free_list(pieces, piece);
	piece.right = rect.right;
	piece.left = overlap.right;
	if (piece.width() > 0)
		m_free_rect_list->push_back_use_free_list(pieces, piece);
	piece = rect;
	piece.top = overlap.bottom;
	if (piece.height() > 0)
		m_free_rect_list->push_back_use_free_list(pieces, piece);
	return true;
}

inline void t_sorted_clip_list::split_tree_against_rect(t_quadtree_node& node, t_screen_rect& hole,
                                                        std::list<t_screen_rect>& pieces, int level)
{
	split_rect(node, hole, pieces);
	level++;
	if (level > m_level_count)
		return;
	if (quadnode_intersect_with_rect(m_nodes[node.top_left], hole) == true)
		split_tree_against_rect(m_nodes[node.top_left], hole, pieces, level);
	if (quadnode_intersect_with_rect(m_nodes[node.top_right], hole) == true)
		split_tree_against_rect(m_nodes[node.top_right], hole, pieces, level);
	if (quadnode_intersect_with_rect(m_nodes[node.bottom_left], hole) == true)
		split_tree_against_rect(m_nodes[node.bottom_left], hole, pieces, level);
	if (quadnode_intersect_with_rect(m_nodes[node.bottom_right], hole) == true)
		split_tree_against_rect(m_nodes[node.bottom_right], hole, pieces, level);
}

inline void t_sorted_clip_list::split_rect(t_quadtree_node& node, t_screen_rect& hole, std::list<t_screen_rect>& pieces)
{
	if (node.rects.empty())
		return;

	std::list<std::list<t_screen_rect>::iterator>::iterator position = node.rects.begin();

	while (position != node.rects.end())
	{
		if (::intersect(hole, **position) == true)
		{
			if (hole.contains(**position) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, *position);
				position = node.rects.erase(position);
				check_m_rects();
				continue;
			}
			if (split_rect(hole, **position, pieces) == true)
			{
				m_free_rect_list->add_to_free_list(m_rects, *position);
				position = node.rects.erase(position);
				check_m_rects();
				continue;
			}
		}
		position++;
	}
}

inline t_quadtree_node* t_sorted_clip_list::find_insert_node(t_quadtree_node& node, t_screen_rect& rect, int level)
{
	level++;
	if (level > m_level_count)
		return &node;
	if (m_nodes[node.top_left].area.contains(rect) == true)
		return find_insert_node(m_nodes[node.top_left], rect, level);
	if (m_nodes[node.top_right].area.contains(rect) == true)
		return find_insert_node(m_nodes[node.top_right], rect, level);
	if (m_nodes[node.bottom_left].area.contains(rect) == true)
		return find_insert_node(m_nodes[node.bottom_left], rect, level);
	if (m_nodes[node.bottom_right].area.contains(rect) == true)
		return find_insert_node(m_nodes[node.bottom_right], rect, level);
	return &node;
}

inline void t_sorted_clip_list::resort_all()
{
	check_m_rects();
	m_free_rect_list->clear_rect_list(m_new_rects);

	std::vector<t_quadtree_node>::iterator node = m_nodes.begin();

	m_root.rects.clear();
	while (node != m_nodes.end())
	{
		if (!node->rects.empty())
			node->rects.clear();
		node++;
	}

	std::list<t_screen_rect>::iterator position;
	int                                level = 0;

	for (position = m_rects.begin(); position != m_rects.end(); position++)
	{
		t_quadtree_node* insert_node = find_insert_node(m_root, *position, level);

		insert_node->rects.push_back(position);
	}
	check_m_rects();
}

VA(0x0085a690, 0x125)
void t_sorted_clip_list::offset(t_screen_point const& distance)
{
	std::list<t_screen_rect>::iterator position;

	check_m_rects();
	for (position = m_rects.begin(); position != m_rects.end(); position++)
		*position += distance;
	resort_all();
	check_m_rects();
}

VA(0x0085a7c0, 0x113)
void t_sorted_clip_list::clear(t_screen_rect const& rect)
{
	check_m_rects();

	std::vector<t_quadtree_node>::iterator node = m_nodes.begin();

	m_root.rects.clear();
	while (node != m_nodes.end())
	{
		if (!node->rects.empty())
			node->rects.clear();
		node++;
	}
	m_free_rect_list->clear_rect_list(m_rects);
	insert(rect, false);
	check_m_rects();
}

// Dead in retail (never called): tells the developers how many rectangles of a list overlap
// and how many are the same.
//
// Evidence: size and calls of both functions are those of the debug build, and the Mac version
// still has the name of the file and the four texts. Neither says what the 22 bytes behind the
// first "j++" and the 7 bytes behind "duplicates++" set, because nothing reads it. A counter, a
// copy of it and a number set to 0 have the 22 bytes, and the same number set to 1 has the 7; so
// these three are a guess that makes sense, and all names of locals are ours.
void check_for_duplicates(std::list<t_screen_rect>& rects)
{
	std::list<t_screen_rect>::iterator i;
	std::list<t_screen_rect>::iterator j;

	i = rects.begin();

	int index = 0;

	DEBUG_MESSAGE(format_string("m_rect size %i\n", rects.size()).c_str());

	t_screen_rect first;
	int           intersections = 0;
	int           width = 0;
	int           height = 0;
	t_screen_rect overlap;
	int           duplicates = 0;
	bool          found = false;
	bool          overlaps = false; // Dead in retail (never read)
	int           other_index; // of the rectangle that j begins with. Dead in retail (never read)
	int           is_duplicate; // the rectangle of i has an equal one. Dead in retail (never read)

	while (i != rects.end())
	{
		j = i;
		j++;
		index++;
		other_index = index;
		is_duplicate = 0;
		while (j != rects.end())
		{
			if (::intersect(*i, *j))
			{
				first = *i;

				t_screen_rect second = *j;

				overlap = intersection(first, second);
				if (first == second)
				{
					found = true;
					j++;
					duplicates++;
					is_duplicate = 1;
				}
				if (overlap.width() > 0 && overlap.height() > 0)
				{
					width += overlap.width();
					height += overlap.height();
					intersections++;
				}
			}
			j++;
		}
		i++;
	}
	if (found)
	{
		DEBUG_MESSAGE(format_string("%i intersections within the rect list\n", intersections).c_str());
		DEBUG_MESSAGE(format_string("%i duplicates\n", duplicates).c_str());
		DEBUG_MESSAGE(format_string("%i x %i avg_width x avg_height\n", width / intersections, height / intersections).c_str());
	}
}

// Dead in retail (never called): the same for the list of the region, and then whether each
// rectangle lies in the area of its node. The first statement switches it off.
//
// Evidence: the debug build has nothing in front of the first loop but a jump of five bytes,
// because the compiler leaves out what stands between a "return" and the next label. The text of
// the last message is a guess, and so is "+ 1": three bytes stand there between begin() and the
// assignment. The return behind the messages can be an else as well.
void t_sorted_clip_list::verify_tree()
{
	return;

	int missing = 0;

	std::list<t_screen_rect>::iterator i;
	std::list<t_screen_rect>::iterator j;

	i = m_rects.begin();

	int index = 0;

	DEBUG_MESSAGE(format_string("m_rect size %i\n", m_rects.size()).c_str());

	t_screen_rect first;
	int           intersections = 0;
	int           width = 0;
	int           height = 0;
	t_screen_rect overlap;
	int           duplicates = 0;
	bool          found = false;
	bool          overlaps = false; // Dead in retail (never read)
	int           other_index; // of the rectangle that j begins with. Dead in retail (never read)
	int           is_duplicate; // the rectangle of i has an equal one. Dead in retail (never read)

	while (i != m_rects.end())
	{
		j = i;
		j++;
		index++;
		other_index = index;
		is_duplicate = 0;
		while (j != m_rects.end())
		{
			if (::intersect(*i, *j))
			{
				first = *i;

				t_screen_rect second = *j;

				overlap = intersection(first, second);
				if (first == second)
				{
					found = true;
					j++;
					duplicates++;
					is_duplicate = 1;
				}
				if (overlap.width() > 0 && overlap.height() > 0)
				{
					width += overlap.width();
					height += overlap.height();
					intersections++;
				}
			}
			j++;
		}
		i++;
	}
	if (found)
	{
		DEBUG_MESSAGE(format_string("%i intersections within the rect list\n", intersections).c_str());
		DEBUG_MESSAGE(format_string("%i duplicates\n", duplicates).c_str());
		DEBUG_MESSAGE(format_string("%i x %i avg_width x avg_height\n", width / intersections, height / intersections).c_str());
		return;
	}

	std::vector<t_quadtree_node>::iterator node = m_nodes.begin() + 1;

	while (node != m_nodes.end())
	{
		std::list<std::list<t_screen_rect>::iterator>::iterator place = node->rects.begin();

		while (place != node->rects.end())
		{
			if (!quadnode_intersect_with_rect(*node, **place))
				missing++;
			place++;
		}
		node++;
	}
	if (missing > 0)
		DEBUG_MESSAGE(format_string("%i duplicates\n", missing).c_str());
}
