#include "precompiled.h"

#include "dump_entire_map_image.h"

#include <assert.h>
#include <fstream>
#include <memory>
#include <string.h>

#include "abstract_adventure_map.h"
#include "convert_16_bit.h"
#include "map_renderer.h"
#include "platform/file.h"
#include "streambuf_operators.h"
#include "tile_height.h"
#include "tile_size.h"

namespace
{
	// The map renderer draws into a buffer of the size of the whole map, which is taken
	// away from it afterwards.
	class t_entire_map_bitmap_creater : private t_map_renderer_client
	{
	public:
		std::unique_ptr<t_abstract_bitmap<u16> > operator()(t_abstract_adventure_map const& map, i32 level);

	private:
		virtual t_shared_ptr<t_abstract_bitmap<u16> > create_back_buffer(t_screen_point const& size);
		virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);

		t_shared_ptr<t_memory_bitmap<u16> > m_back_buffer;
		t_map_renderer*                                m_map_renderer;
	};

	// The two headers of a bitmap file, as Windows declares them.
#pragma pack(push, 2)
	struct BITMAPFILEHEADER
	{
		u16 bfType;
		u32   bfSize;
		u16 bfReserved1;
		u16 bfReserved2;
		u32   bfOffBits;
	};
#pragma pack(pop)

	struct BITMAPINFOHEADER
	{
		u32   biSize;
		i32            biWidth;
		i32            biHeight;
		u16 biPlanes;
		u16 biBitCount;
		u32   biCompression;
		u32   biSizeImage;
		i32            biXPelsPerMeter;
		i32            biYPelsPerMeter;
		u32   biClrUsed;
		u32   biClrImportant;
	};

	i32 const BI_RGB = 0;

	char const k_file_name[] = "entire_map.bmp";

	std::unique_ptr<t_abstract_bitmap<u16> >
	t_entire_map_bitmap_creater::operator()(t_abstract_adventure_map const& map, i32 level)
	{
		t_map_renderer map_renderer(*this, map);

		m_map_renderer = &map_renderer;
		map_renderer.set_view_level(level);
		// The picture begins this far above the map, because high ground is drawn there.
		map_renderer.move_view(t_screen_point(0, -k_max_tile_height),
                         map.get_view_size() + t_screen_point(0, k_max_tile_height));
		assert(m_back_buffer.get() != NULL);
		map_renderer.move_view(t_screen_point(0, 0), t_screen_point(0, 0));
		assert(m_back_buffer.unique());

		std::unique_ptr<t_abstract_bitmap<u16> > result(m_back_buffer.release().release());

		return result;
	}

	t_shared_ptr<t_abstract_bitmap<u16> > t_entire_map_bitmap_creater::create_back_buffer(t_screen_point const& size)
	{
		m_back_buffer = new t_memory_bitmap<u16>(size.x, size.y);
		return m_back_buffer;
	}

	void t_entire_map_bitmap_creater::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
	{
		std::vector<t_screen_rect>::const_iterator stop = rects.end();
		std::vector<t_screen_rect>::const_iterator rect;

		for (rect = rects.begin(); rect != stop; rect++)
			m_map_renderer->update(*rect);
	}

	// Writes a bitmap file with 24 bits per pixel, the lowest row first.
	//
	// The format wants rows of a multiple of four bytes. Nothing fills them up, but the width of a
	// map is always a multiple of 32 pixels.
	void write_bitmap(std::streambuf& stream, t_abstract_bitmap<u16> const& bitmap)
	{
		BITMAPFILEHEADER file_header;

		memset(&file_header, 0, sizeof(file_header));
		memcpy(&file_header.bfType, "BM", 2);
		file_header.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)
		                   + bitmap.get_width() * bitmap.get_height() * sizeof(t_pixel_24);
		file_header.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		write(stream, &file_header, sizeof(file_header));

		BITMAPINFOHEADER info_header;

		memset(&info_header, 0, sizeof(info_header));
		info_header.biSize = sizeof(info_header);
		info_header.biWidth = bitmap.get_width();
		info_header.biHeight = bitmap.get_height();
		info_header.biPlanes = 1;
		info_header.biBitCount = 24;
		info_header.biCompression = BI_RGB;
		write(stream, &info_header, sizeof(info_header));

		i32                   width = bitmap.get_width();
		i32                   height = bitmap.get_height();
		u16 const* row = bitmap.advance_line(bitmap.get_data_ptr(), height - 1);

		for (i32 y = 0; y < height; y++, row = bitmap.advance_line(row, -1))
		{
			u16 const* ptr = row;

			for (i32 x = 0; x < width; x++, ptr++)
			{
				t_pixel_24 pixel = convert_to_24_bit(*ptr);

				write(stream, &pixel, sizeof(pixel));
			}
		}
	}

	void write_bitmap(t_abstract_bitmap<u16> const& bitmap)
	{
		std::filebuf file;

		if (file.open(platform::file_to_write(k_file_name).c_str(), std::ios::out | std::ios::binary) != NULL)
			write_bitmap(file, bitmap);
	}
}

void dump_entire_map_image(t_abstract_adventure_map const& map, i32 level)
{
	t_entire_map_bitmap_creater bitmap_creater;

	write_bitmap(*bitmap_creater(map, level));
}
