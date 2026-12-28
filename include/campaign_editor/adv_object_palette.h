// One palette of objects of the editor's map: a name, and the objects that the user can put on the
// map from it.
//
// A palette is read as text for each object, and an object is only made of its text when somebody
// asks for it, or when the program has nothing else to do.
//
// Evidence: the names of the unit and of t_adv_object_palette::t_object_node are in the type
// information. All other names are ours. The functions stand in the executable in the order of the
// alphabet, and so do those of the viewer in its table, and the names here keep to that.
#ifndef ADV_OBJECT_PALETTE_H
#define ADV_OBJECT_PALETTE_H

#include <iosfwd>
#include <memory>
#include <string>

#include "editor_adv_object.h"
#include "owned_ptr.h"

class t_adv_object_palette;

// Learns what happens to a palette.
class t_adv_object_palette_viewer
{
public:
	virtual void on_adv_object_inserted(t_adv_object_palette& palette, int index);
	virtual void on_adv_object_moved(t_adv_object_palette& palette, int old_index, int new_index);
	virtual void on_adv_object_removed(t_adv_object_palette& palette, t_editor_adv_object& object);
	virtual void on_adv_object_replaced(t_adv_object_palette& palette, int index);
	virtual void on_cleared(t_adv_object_palette& palette);
	virtual void on_clearing(t_adv_object_palette& palette);
	virtual void on_destroyed(t_adv_object_palette& palette);
	virtual void on_moving_adv_object(t_adv_object_palette& palette, int old_index, int new_index);
	virtual void on_removing_adv_object(t_adv_object_palette& palette, int index);
	virtual void on_replacing_adv_object(t_adv_object_palette& palette, int index);

protected:
	~t_adv_object_palette_viewer()
	{
	}
}; // SIZE(t_adv_object_palette_viewer, 0x4)

class t_adv_object_palette
{
public:
	class t_impl; // only the source knows it

	// An object of the palette, or its text as long as nobody needs the object. The nodes that are
	// still to be loaded form a ring.
	class t_object_node
	{
	public:
		t_object_node();
		t_object_node(std::auto_ptr<t_editor_adv_object> object);
		t_object_node(std::string const& text, bool is_old, int version);
		~t_object_node();

		t_object_node& get_next() const
		{
			return *m_next;
		}
		t_editor_adv_object& get_object();
		void                 link(t_object_node& next);
		void                 load();
		void                 unlink();

	private:
		friend class t_impl;

		std::string                      m_text; // empty as soon as there is the object
		bool                             m_is_old; // written by an older version of the editor
		int                              m_version;
		t_owned_ptr<t_editor_adv_object> m_object;
		t_object_node*                   m_next;
		t_object_node*                   m_previous;
	}; // SIZE(t_adv_object_palette::t_object_node, 0x24)

	t_adv_object_palette(std::string const& name = std::string());
	~t_adv_object_palette();

	void                                 add(std::auto_ptr<t_editor_adv_object> object);
	void                                 add_viewer(t_adv_object_palette_viewer* viewer);
	std::string const&                   get_name() const;
	t_editor_adv_object&                 get_object(int index) const;
	int                                  get_object_count() const;
	t_object_node&                       get_object_node(int index) const;
	void                                 insert(int index, std::auto_ptr<t_editor_adv_object> object);
	void                                 move(int old_index, int new_index);
	bool                                 read(std::streambuf& stream);
	std::auto_ptr<t_editor_adv_object>   remove(int index);
	void                                 remove_viewer(t_adv_object_palette_viewer* viewer);
	std::auto_ptr<t_editor_adv_object>   replace(int index, std::auto_ptr<t_editor_adv_object> object);
	bool                                 write(std::streambuf& stream) const;

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_adv_object_palette, 0x4)

#endif
