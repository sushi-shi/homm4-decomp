#ifndef HOMM4_EDITORRESOURCES_ARTWORK_H
#define HOMM4_EDITORRESOURCES_ARTWORK_H

#include "editor_resources/Picture.h"
#include "editor_resources/ProgramFile.h"

namespace editorresources
{
	struct Artwork
	{
		Picture toolbar;
		Icon icon;
	};

	// Only the DIB strip and window icons are read from the resource directory.
	Result<Artwork> readArtwork(std::vector<u8> file, i32 mainFrame, i32 buttons);

	// The pictures of buttons in dialogs: the largest of an icon if there is one with the number, or else the bitmap, whose
	// grey ground is transparent. A picture that is not there or damaged is empty.
	std::vector<Picture> readButtonPictures(std::vector<u8> file, std::vector<i32> const& numbers);
}

#endif
