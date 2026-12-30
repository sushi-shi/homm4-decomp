// The palettes that stand together on one page of the palette window, under one name.
#ifndef ADV_OBJECT_PALETTE_GROUP_H
#define ADV_OBJECT_PALETTE_GROUP_H

#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "adv_object_palette.h"
#include "shared_ptr.h"
#include "vector_set.h"

class t_adv_object_palette_group;

// Learns what happens to a group.
class t_adv_object_palette_group_viewer
{
public:
	virtual void on_cleared(t_adv_object_palette_group& group);
	virtual void on_clearing(t_adv_object_palette_group& group);
	virtual void on_destroyed(t_adv_object_palette_group& group);
	virtual void on_moving_palette(t_adv_object_palette_group& group, i32 old_index, i32 new_index);
	virtual void on_palette_inserted(t_adv_object_palette_group& group, i32 index);
	virtual void on_palette_moved(t_adv_object_palette_group& group, i32 old_index, i32 new_index);
	virtual void on_palette_removed(t_adv_object_palette_group& group, t_adv_object_palette& palette);
	virtual void on_removing_palette(t_adv_object_palette_group& group, i32 index);

protected:
	~t_adv_object_palette_group_viewer()
	{
	}
};

class t_adv_object_palette_group
{
public:
	t_adv_object_palette_group(std::string const& name = std::string());
	~t_adv_object_palette_group();

	void               add_viewer(t_adv_object_palette_group_viewer* viewer);
	std::string const& get_name() const
	{
		return m_name;
	}
	t_adv_object_palette& get_palette(i32 index) const;
	i32                   get_palette_count() const
	{
		return m_palettes.size();
	}
	void                                insert(i32 index, std::unique_ptr<t_adv_object_palette> palette);
	void                                move(i32 old_index, i32 new_index);
	bool                                read(std::streambuf& stream);
	std::unique_ptr<t_adv_object_palette> remove(i32 index);
	void                                remove_viewer(t_adv_object_palette_group_viewer* viewer);
	bool                                write(std::streambuf& stream) const;

private:
	typedef std::vector<t_shared_ptr<t_adv_object_palette> > t_palette_list;

	void clear();

	std::string                                       m_name;
	t_palette_list                                    m_palettes;
	t_vector_set<t_adv_object_palette_group_viewer*> m_viewers;
};

#endif
