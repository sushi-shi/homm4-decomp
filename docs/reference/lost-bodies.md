# Bodies of functions that are not in the source

The debug build of October 2002 has functions that nothing in Complete calls. Of that build only the linker map is left: it gives
the size of a function and the places of its calls, not its code. `config/reviews/absent.tsv` lists those that our source lacks.

This page keeps the bodies that we have for some of them and that cannot stand in the source yet, because a function that they call
is missing or because more than one body fits. **All code here is our reconstruction, not the original's.** "Equal" means:
compiled as the debug build was, it has the size of 2002 and every call at the same place. That proves the lengths of the
statements and the number and order of the calls. It does not prove names, and two statements of one length look the same.

## t_palette_creator::create

One body is equal: 0x607 bytes, 67 of 67 calls. It is not in the source because it calls `t_color_cube::init`, the
`t_color_cube::cut` that chooses the axis, and `t_palette_creator::set_reserved_colors`. Nobody knows their bodies, and LINK
reports a missing name also when only a dead function calls it. **It waits for these three.**

It finds a palette by cutting the space of colors in two again and again, and remembers the cuts in a tree, so that `get_index`
can find the place of any color.

```cpp
void t_palette_creator::create(int count, int reserved, bool use_all)
{
	int                                                i;
	int                                                size = m_colors.size();
	std::list<t_counted_ptr<t_color_count> >::iterator color;

	if (use_all)
	{
		count = size;
		set_reserved_colors(reserved);
		i = reserved;
		m_palette.resize(count + reserved);
		for (color = m_colors.begin(); color != m_colors.end(); color++)
		{
			m_palette[i] = t_pixel_24((*color)->m_color[0], (*color)->m_color[1], (*color)->m_color[2]);
			(*color)->m_index = i;
			i++;
		}
		return;
	}

	std::vector<int> leaves; // of each cube, in m_tree
	t_color_tree     node;

	m_cubes.resize(count);
	{
		std::vector<t_counted_ptr<t_color_count> >         colors;
		std::list<t_counted_ptr<t_color_count> >::iterator color;

		colors.reserve(size);
		for (color = m_colors.begin(); color != m_colors.end(); color++)
			colors.push_back(*color);
		m_cubes[0].init(colors);
		node.m_leaf = true;
		node.m_index = reserved;
		m_tree.push_back(node);
		leaves.push_back(0);
	}

	int cubes;

	for (cubes = 1; cubes < count; cubes++)
	{
		int best = 0;

		for (i = 1; i < cubes; i++)
		{
			if (m_cubes[i].m_sum.get_variance() > m_cubes[best].m_sum.get_variance())
				best = i;
		}
		if (m_cubes[best].m_sum.get_variance() == 0)
			break;

		t_axis axis = m_cubes[best].cut(m_cubes[cubes]);
		int    left = m_tree.size();

		node.m_leaf = true;
		node.m_index = cubes + reserved;
		m_tree.push_back(node);
		leaves.push_back(left);

		int parent = leaves[best];
		int right = m_tree.size();

		node = m_tree[parent];
		m_tree.push_back(node);
		leaves[best] = right;
		node.m_leaf = false;
		node.m_left = left;
		node.m_right = right;
		node.m_axis = axis;
		node.m_value = m_cubes[best].get_min_color(axis);
		m_tree[parent] = node;
	}
	count = cubes;
	m_palette.resize(count + reserved);
	for (i = 0; i < count; i++)
	{
		m_palette[i + reserved] = m_cubes[i].m_sum.get_average();
		m_cubes[i].set_indexes(i + reserved);
	}
	set_reserved_colors(reserved);
}
```

| | |
| --- | --- |
| Proven by the map | the types of the parameters and of the containers, that there is a `t_color_tree`, the size, the number and the places of the calls |
| Follows from the lengths | the two ways through the function, the loops, a `t_color_tree` with one `bool` that is copied as a whole |
| Read from lengths alone, weak | the start of the `use_all` way: 32 bytes between the first loop variable and the next call. `count = size` and a call of `set_reserved_colors` in front of the resizing fill them exactly, but the palette has no places yet when it is called |
| Ours | all names of parameters, locals and members, `use_all` among them, which member of the tree stands where, and which side is the left one |
| Not tried | other bodies with the same lengths. This one was not varied as `get_index` was |

The release compiler gives 0x5f0 bytes with 40 relocations, and an exception part of 0x28 bytes with 5.

## t_palette_creator::get_index

Three bodies are equal: 0xe8 bytes, 3 of 3 calls. (The map says 0xf2, because it is the last function of its object and only the
place of the last call, that of `/GZ`, shows its end.) All ask `find` first and then go down the tree, copying each place of it. They
differ in what they do with a color that is not known. The release compiler gives 0xa0 bytes for the first and 0x90 for the
others, with one relocation, so the length of the function in the original's objects would decide.

The first keeps what it finds. An index of 0 means "not known yet":

```cpp
int t_palette_creator::get_index(t_pixel_24 const& color)
{
	t_color_count* entry = find(color, true);

	if (entry->m_index != 0)
		return entry->m_index;

	t_pixel_24   copy = color;
	int          index = 0;
	t_color_tree node;

	while (true)
	{
		node = m_tree[index];
		if (node.m_leaf)
			break;
		index = reinterpret_cast<unsigned char*>(&copy)[2 - node.m_axis] < node.m_value ? node.m_left : node.m_right;
	}
	entry->m_index = node.m_index;
	return entry->m_index;
}
```

The second has another loop and another end, and does not keep the index:

```cpp
int t_palette_creator::get_index(t_pixel_24 const& color)
{
	t_color_count* entry = find(color, true);

	if (entry->m_index != 0)
		return entry->m_index;

	t_pixel_24   copy = color;
	int          index = 0;
	t_color_tree node;

	while (true)
	{
		node = m_tree[index];
		if (node.m_leaf)
			break;

		bool left = reinterpret_cast<unsigned char*>(&copy)[2 - node.m_axis] < node.m_value;

		if (left)
			index = node.m_left;
		else
			index = node.m_right;
	}
	index = node.m_index;
	return index;
}
```

The third does not add the color:

```cpp
int t_palette_creator::get_index(t_pixel_24 const& color)
{
	t_color_count* entry = find(color, false);

	if (entry == 0)
	{
		unsigned short values[3] = { color.red, color.green, color.blue };
		int            index = 0;
		t_color_tree   node;

		while (true)
		{
			node = m_tree[index];
			if (node.m_leaf)
				break;

			bool left = values[node.m_axis] < node.m_value;

			if (left)
				index = node.m_left;
			else
				index = node.m_right;
		}
		return node.m_index;
	}
	return entry->m_index;
}
```

## construct_dib_section

Two bodies are equal: 0x163 bytes, 7 of 7 calls. The third parameter is the number of bytes of a pixel in the first and of bits in
the second. The release compiler gives 0xc0 bytes for the first and 0xb0 for the second, with 3 relocations.

```cpp
void construct_dib_section(int width, int height, unsigned int pixel_size, HBITMAP& handle, void*& data_ptr, int& pitch)
{
	assert(width > 0);
	assert(height > 0);

	BITMAPINFOHEADER header = { 0 };

	header.biSize = sizeof(header);
	header.biWidth = width;
	header.biHeight = -height;
	header.biPlanes = 1;
	header.biBitCount = pixel_size * 8;
	header.biCompression = BI_RGB;
	header.biSizeImage = ((width * pixel_size * 8 + 31) & ~31) / 8 * height;
	header.biXPelsPerMeter = 0;
	header.biYPelsPerMeter = 0;
	header.biClrUsed = 0;
	header.biClrImportant = 0;

	t_client_dc dc(0);

	handle = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &data_ptr, 0, 0);

	int bytes = width * pixel_size;

	bytes += 3;
	bytes -= bytes & 3;
	pitch = bytes;
}
```

```cpp
void construct_dib_section(int width, int height, unsigned int bits, HBITMAP& handle, void*& data_ptr, int& pitch)
{
	assert(width > 0);
	assert(height > 0);

	struct
	{
		BITMAPINFOHEADER header;
		DWORD            masks[3];
	} info = { 0 };

	info.header.biSize = sizeof(BITMAPINFOHEADER);
	info.header.biWidth = width;
	info.header.biHeight = -height;
	info.header.biPlanes = 1;
	info.header.biBitCount = bits;
	info.header.biCompression = BI_RGB;
	info.header.biSizeImage = 0;
	info.header.biXPelsPerMeter = 0;
	info.header.biYPelsPerMeter = 0;
	info.header.biClrUsed = 0;
	info.header.biClrImportant = 0;
	info.masks[0] = 0;
	info.masks[1] = 0;
	info.masks[2] = 0;

	t_client_dc dc(0);

	handle = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&info), DIB_RGB_COLORS, &data_ptr, 0, 0);

	int bytes = (width * bits + 7) / 8;

	bytes += 3;
	pitch = bytes - (bytes & 3);
}
```

## What is known of t_palette_creator::set_reserved_colors

No body. Its size is 0x192, with ten calls at 31 a5 c9 d6 f9 106 129 135 16b 188; the last one is that of `/GZ`.

- c9, f9 and 129 take a place of the palette. d6, 106 and 135 are `abs` of the difference between one part of a color and that
  of the place: red, green, blue. `abs(color.red - m_palette[j].red)` and its like give the 8, 8 and 7 bytes in front of these
  calls (compiled).
- The 49 bytes in front of 16b are, by calculation, the end of a search for the nearest or the farthest color (a sum, a
  comparison, two assignments, a jump), and 16b takes one more place of the palette, which is set.
- Between two of the three pairs stand 15 bytes for the part of the color and the index of the palette together. By calculation
  these fit: a `t_pixel_24` on the stack and an `unsigned short` or `unsigned char` as index (7 + 8), or a static table
  `int [][3]` and an `int` as index (12 + 3). Neither is compiled.
- Not known: what the calls 31 and a5 are, and where the colors come from.
