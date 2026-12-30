#include "va.h"

#include "editor_adv_object_io.h"

#include <algorithm>
#include <string>

#include "adv_actor_model_cache.h"
#include "adv_object_model.h"
#include "adv_object_model_cache.h"
#include "bad_type_dialog.h"
#include "cached_ptr.h"
#include "create_default_army.h"
#include "editor_adv_object.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_army.h"
#include "editor_stationary_adv_object.h"
#include "streambuf_operators.h"

// What stands in front of an object in the file. The names are ours.
enum t_adv_object_kind
{
	k_adv_object_kind_stationary, // the name and the type of the model follow
	k_adv_object_kind_army,

	k_adv_object_kind_count
};

namespace
{
	// Writes what read_editor_adv_object must know to make the object.
	class t_editor_adv_object_writer : private t_editor_adv_object_visitor
	{
	public:
		virtual bool visit(t_editor_army const& object);
		virtual bool visit(t_editor_stationary_adv_object const& object);
		bool         write(std::streambuf& stream, t_editor_adv_object const& object);

	private:
		std::streambuf* m_stream;
	};
}

// Retail bug: if writing a stationary object type fails, visit returns false. This only asks
// accept to visit the base class. The writer still reports success unless an exception escapes.
VA(0x0053eaf0, 0x66)
bool t_editor_adv_object_writer::write(std::streambuf& stream, t_editor_adv_object const& object)
{
	m_stream = &stream;
	try
	{
		object.accept(*this);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x0053eb60, 0x3c)
bool t_editor_adv_object_writer::visit(t_editor_army const& object)
{
	put<unsigned char>(*m_stream, k_adv_object_kind_army);
	return true;
}

VA(0x0053eba0, 0x144)
bool t_editor_adv_object_writer::visit(t_editor_stationary_adv_object const& object)
{
	put<unsigned char>(*m_stream, k_adv_object_kind_stationary);
	*m_stream << object.get_model_name();
	if (!::write(*m_stream, object.get_model().get_qualified_type()))
		return false;
	return true;
}

namespace
{
	// Older files have the directories of the models in the name.
	VA(0x0053ecf0, 0x151)
	std::string read_model_name(std::streambuf& stream)
	{
		std::string result;

		stream >> result;
		std::replace(result.begin(), result.end(), '/', '-');
		return result;
	}
}

namespace
{
	VA(0x0053ee50, 0x3b3)
	std::auto_ptr<t_editor_stationary_adv_object> read_stationary_adv_object(std::streambuf& stream, t_adv_object_source source,
	                                                                                int version,
	                                                                                t_adv_object_type_change_set& accepted_changes)
	{
		std::string model_name;

		try
		{
			read_model_name(stream).swap(model_name);
		}
		catch (t_streambuf_read_failure const&)
		{
			return std::auto_ptr<t_editor_stationary_adv_object>(NULL);
		}

		t_resource_cache<t_adv_object_model> model_cache = get_adv_object_model_cache(model_name);
		t_cached_ptr<t_adv_object_model>     model = model_cache.get();

		if (model.get() == NULL)
			return std::auto_ptr<t_editor_stationary_adv_object>(NULL);

		t_qualified_adv_object_type type;

		if (version >= k_object_version_with_qualified_type)
		{
			if (!read(stream, type))
				return std::auto_ptr<t_editor_stationary_adv_object>(NULL);
		}
		else
			type = model->get_qualified_type();
		if (type != model->get_qualified_type())
		{
			typedef t_adv_object_type_change_set::value_type t_adv_object_type_change;

			bool                     accepted = true;
			t_adv_object_type_change change(model->get_qualified_type(), type);

			if (accepted_changes.find(change) == accepted_changes.end())
				switch (ask_bad_type(type, model->get_qualified_type(), model_name, source))
				{
				case k_bad_type_change:
					break;
				case k_bad_type_change_all:
					accepted_changes.insert(t_adv_object_type_change(model->get_qualified_type(), type));
					break;
				default:
					accepted = false;
					break;
				}
			if (accepted)
			{
				std::auto_ptr<t_editor_stationary_adv_object> old_object = create_editor_adv_object(type, model_cache);

				if (!old_object->read(stream))
					return std::auto_ptr<t_editor_stationary_adv_object>(NULL);

				std::auto_ptr<t_editor_stationary_adv_object> new_object = create_editor_adv_object(model->get_qualified_type(), model_cache);

				return new_object;
			}
			return std::auto_ptr<t_editor_stationary_adv_object>(NULL);
		}
		else
		{
			std::auto_ptr<t_editor_stationary_adv_object> object = create_editor_adv_object(type, model_cache);

			if (version >= k_object_version_with_data && !object->read(stream))
				return std::auto_ptr<t_editor_stationary_adv_object>(NULL);
			return object;
		}
	}
}

namespace
{
	VA(0x0053f240, 0x1c8)
	std::auto_ptr<t_editor_army> read_army(std::streambuf& stream, int version)
	{
		if (version < k_object_version_with_army_data)
		{
			std::string model_name;

			try
			{
				read_model_name(stream).swap(model_name);
			}
			catch (t_streambuf_read_failure const&)
			{
				return std::auto_ptr<t_editor_army>(NULL);
			}
			map_adv_actor_model_name(model_name).swap(model_name);
			return create_default_army(model_name);
		}

		std::auto_ptr<t_editor_army> army(new t_editor_army);

		// Evidence: 0x53f240+0x160 tests the version again even though it is at least 2 here.
		if (version >= k_object_version_with_data && !army->read(stream))
			return std::auto_ptr<t_editor_army>(NULL);
		return army;
	}
}

// An object in a map, a palette, a brush, the clipboard or in what is dragged:
//
//   0      1
//   +------+-------------------+-------------+--------------------
//   |  0   | name of the model | type of it  | data of the object      stationary
//   +------+-------------------+-------------+--------------------
//   |  1   | data of the army                                         army
//   +------+------------------------------------------------------
//
// The version is not in here. A map and a palette tell it from their own version, the brushes and
// the clipboard have it in front, and what is dragged always has the current one.
VA(0x0053f410, 0x6f)
bool write_editor_adv_object(std::streambuf& stream, t_editor_adv_object const& object)
{
	t_editor_adv_object_writer writer;

	return writer.write(stream, object) && object.write(stream);
}

VA(0x0053f480, 0x1ac)
std::auto_ptr<t_editor_adv_object> read_editor_adv_object(std::streambuf& stream, t_adv_object_source source, int version,
                                                          t_adv_object_type_change_set& accepted_changes)
{
	if (version < 0 || version > k_adv_object_version)
		return std::auto_ptr<t_editor_adv_object>(NULL);

	int kind;

	try
	{
		kind = get<unsigned char>(stream);
		if (kind < 0 || kind >= k_adv_object_kind_count)
			return std::auto_ptr<t_editor_adv_object>(NULL);
	}
	catch (t_streambuf_read_failure const&)
	{
		return std::auto_ptr<t_editor_adv_object>(NULL);
	}

	std::auto_ptr<t_editor_adv_object> result;

	switch (kind)
	{
	case k_adv_object_kind_army:
	{
		std::auto_ptr<t_editor_army> army = read_army(stream, version);

		result = std::auto_ptr<t_editor_adv_object>(army.release());
		break;
	}
	case k_adv_object_kind_stationary:
	{
		std::auto_ptr<t_editor_stationary_adv_object> object = read_stationary_adv_object(stream, source, version, accepted_changes);

		result = std::auto_ptr<t_editor_adv_object>(object.release());
		break;
	}
	}
	return result;
}

VA(0x0053f630, 0x1ec)
std::auto_ptr<t_editor_adv_object> read_editor_adv_object(std::streambuf& stream, t_adv_object_source source, int version)
{
	t_adv_object_type_change_set accepted_changes;

	return read_editor_adv_object(stream, source, version, accepted_changes);
}
