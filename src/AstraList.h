// AstraList.h -- AstraDepth3D's game list (gamelist.json) as text: finding a
// program in it, adding one and taking one out, every other byte left as it is.
//
// The list says which programs' pictures are side by side already ("type": "1"):
//   { ... "games": [ { "title": "Game.exe", "path": "Folder\\Game.exe", "type": "1" }, ... ] ... }
// where path is the last two parts of the program's own. What the fields mean was
// worked out by nautymac for Flato3D (see AstraDepth.h).
//
// Its names are Chinese, in the GBK encoding: the second byte of a GBK character
// can be the same as '\', '[' or '{', so the reader steps over such pairs whole.
// Nothing here is of Windows' (tools/astratest runs anywhere).
#pragma once
#include <string>

namespace AstraList
{
    enum class Result
    {
        Done,       // (the text was changed)
        Already,    // nothing to do: it is there already / it is not there
        NotAList,   // no "games" list, or the file is not in a form known here
        BadEntry,   // not "folder\program", or not plain ASCII
    };

    // entry: "<folder>\<program>.exe", plain ASCII, one backslash, unescaped.
    bool ValidEntry(const std::string& entry);

    // The text has a "games" list this can read.
    bool Readable(const std::string& text);

    // The entry's type as the list has it ("1": side by side); "" when it has no
    // type; false when the program is not in the list. (Not case-sensitive.)
    bool Find(const std::string& text, const std::string& entry, std::string* type = nullptr);

    // Added at the end of the list as a side-by-side program; or taken out.
    // Text is unchanged unless the result is Done.
    Result Add(std::string& text, const std::string& entry);
    Result Remove(std::string& text, const std::string& entry);
}
