#include "editor_resources/Artwork.h"

#include "Dib.h"
#include "Reader.h"

#include <map>
#include <utility>

namespace editorresources
{
    Result<Artwork> readArtwork(std::vector<u8> file, i32 mainFrame, i32 buttons)
    {
        auto result = ProgramFile::read(std::move(file));
        if (auto* problem = std::get_if<Problem>(&result))
            return *problem;
        auto& program = std::get<ProgramFile>(result);
        auto* toolbar = program.find(kBitmapType, mainFrame);
        auto* group = program.find(kIconGroupType, mainFrame);
        if (!toolbar || !group)
            return Problem{ "The editor image lacks a toolbar or window icon." };
        try
        {
            Artwork art;
            art.toolbar = readBitmap(program.data(*toolbar));
            if (art.toolbar.width != 16 * buttons || art.toolbar.height != 15)
                return Problem{ "The toolbar belongs to another edition of the editor." };
            makeTransparent(art.toolbar, kOpaque | 0xc0c0c0);

            Reader directory(program.data(*group));
            std::map<std::pair<i32, i32>, IconSize> sizes;
            auto count = directory.u16At(4);
            for (u32 i = 0; i < count; ++i)
            {
                auto* item = program.find(kIconType, directory.u16At(6 + 14 * i + 12));
                if (!item)
                    throw Damaged("An icon size is missing.");
                auto icon = readIcon(program.data(*item));
                auto& best = sizes[{ icon.picture.width, icon.picture.height }];
                if (best.bitsPerPixel < icon.bitsPerPixel)
                    best = std::move(icon);
            }
            for (auto& [size, icon] : sizes)
                art.icon.push_back(std::move(icon.picture));
            return art;
        }
        catch (Damaged const& damaged)
        {
            return Problem{ damaged.what() };
        }
    }

    std::vector<Picture> readButtonPictures(std::vector<u8> file, std::vector<i32> const& numbers)
    {
        std::vector<Picture> pictures(numbers.size());
        auto result = ProgramFile::read(std::move(file));
        auto* program = std::get_if<ProgramFile>(&result);
        for (size_t place = 0; program && place < numbers.size(); ++place)
        {
            try
            {
                auto& picture = pictures[place];
                if (auto* group = program->find(kIconGroupType, numbers[place]))
                {
                    Reader directory(program->data(*group));
                    for (u32 i = 0; i < directory.u16At(4); ++i)
                    {
                        auto* item = program->find(kIconType, directory.u16At(6 + 14 * i + 12));
                        if (!item)
                            continue;
                        auto icon = readIcon(program->data(*item));
                        if (icon.picture.width >= picture.width)
                            picture = std::move(icon.picture);
                    }
                }
                else if (auto* bitmap = program->find(kBitmapType, numbers[place]))
                {
                    picture = readBitmap(program->data(*bitmap));
                    makeTransparent(picture, kOpaque | 0xc0c0c0);
                }
            }
            catch (Damaged const&)
            {
                pictures[place] = {};
            }
        }
        return pictures;
    }
}
