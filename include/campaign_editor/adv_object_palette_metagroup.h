// All groups of palettes, as the palette window shows them on its pages.
//
// The groups are read from one file. A file that was written without one of the expansions gets
// the groups of that expansion once from a file of their own, and remembers that it has them.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_H
#define ADV_OBJECT_PALETTE_METAGROUP_H

#include <iosfwd>
#include <memory>
#include <vector>

#include "fixed_ints.h"
#include "adv_object_palette_group.h"
#include "shared_ptr.h"
#include "vector_set.h"

class t_adv_object_palette_metagroup;

// Learns what happens to the groups.
class t_adv_object_palette_metagroup_viewer
{
public:
	virtual void on_cleared(t_adv_object_palette_metagroup& metagroup);
	virtual void on_clearing(t_adv_object_palette_metagroup& metagroup);
	virtual void on_destroyed(t_adv_object_palette_metagroup& metagroup);
	virtual void on_moving_palette_group(t_adv_object_palette_metagroup& metagroup, i32 old_index,
                                      i32 new_index);
	virtual void on_palette_group_inserted(t_adv_object_palette_metagroup& metagroup, i32 index);
	virtual void on_palette_group_moved(t_adv_object_palette_metagroup& metagroup, i32 old_index,
                                     i32 new_index);
	virtual void on_palette_group_removed(t_adv_object_palette_metagroup& metagroup,
                                       t_adv_object_palette_group& group);
	virtual void on_removing_palette_group(t_adv_object_palette_metagroup& metagroup, i32 index);
	virtual void on_replaced(t_adv_object_palette_metagroup& metagroup); // by those of a file
	virtual void on_replacing(t_adv_object_palette_metagroup& metagroup);

protected:
	~t_adv_object_palette_metagroup_viewer()
	{
	}
};

class t_adv_object_palette_metagroup
{
public:
	t_adv_object_palette_metagroup();
	~t_adv_object_palette_metagroup();

	void                        add_viewer(t_adv_object_palette_metagroup_viewer* viewer);
	t_adv_object_palette_group& get_group(i32 index) const;
	i32                         get_group_count() const
	{
		return m_groups.size();
	}
	void insert(i32 index, std::unique_ptr<t_adv_object_palette_group> group);
	void move(i32 old_index, i32 new_index);
	bool read(std::streambuf& stream); // false for a file that cannot be read; the groups stay then
	std::unique_ptr<t_adv_object_palette_group> remove(i32 index);
	void remove_viewer(t_adv_object_palette_metagroup_viewer* viewer);
	bool write(std::streambuf& stream) const;

private:
	typedef std::vector<t_shared_ptr<t_adv_object_palette_group> > t_group_list;

	void clear();

	i32                                                   m_expansion; // the last whose groups are here
	t_group_list                                          m_groups;
	t_vector_set<t_adv_object_palette_metagroup_viewer*> m_viewers;
};

#endif
