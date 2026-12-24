// AstraDepth.h -- the abxylute 3D One (the glasses-free 3D Windows handheld; the
// "Sunday Dragon 3D One" in China), by way of AstraDepth3D, the program that comes
// with it. (DIGIERA's HoloMax has the same screen and the same program.)
//
// The screen has no open interface for its lens or its eye tracking: AstraDepth3D
// is what weaves for it. It takes a program that fills the screen, and draws it
// woven on top. How it treats the picture depends on its own list, gamelist.json
// beside AstraDepth3D.exe: a program listed there with "type": "1" is side by side
// already (left | right, each eye half the width); any other has its 3D made up by
// AI from a flat picture. So Stereo Loom draws side by side over the whole screen
// (DisplayOutput::AstraDepth) and has itself put on that list.
//
// None of this is documented. The list's form and meaning, that it is read only
// when AstraDepth3D starts, and that a listed program is woven, are from nautymac's
// Flato3D (checked there on a 3D One); AstraDepth3D's Ctrl+Up, 3D on and off, from
// nautymac's OnePad. Both MIT, see THIRD_PARTY_NOTICES.txt:
//   https://github.com/nautymac/Flato3D-SR   https://github.com/nautymac/OnePad
// Nothing of AstraDepth3D's is included, or changed beyond that list.
#pragma once

#include <windows.h>
#include <string>

namespace srw::AstraDepth
{
    // AstraDepth3D.exe is in Program Files.
    bool Installed();
    // ... and running now.
    bool Running();

    // How the list has a program (its whole path): not there, side by side, or
    // something else. NoList: AstraDepth3D is not here, or its list can't be read.
    enum class Listing { NoList, NotListed, SideBySide, Other };
    Listing ListingOf(const std::wstring& exe);

    // This program's own path, and the one a window belongs to ("" when not known).
    std::wstring OwnExe();
    std::wstring ExeOf(HWND window);
    std::string  FileName(const std::wstring& exe);   // (for the user: "Game.exe")

    // Puts a program on the list as side by side, or takes it off, then has
    // AstraDepth3D read the list again by closing and starting it. The list is in
    // Program Files, so Stereo Loom runs itself once as administrator to do just
    // this (Windows asks the user); gamelist.json is copied beside itself first
    // (gamelist.json.stereoloom-backup, the first time only). A program the list
    // already has as something else is left as it is, except Stereo Loom itself.
    // Waits for the answer: not for the window's own thread. msg: what happened,
    // for the user.
    bool SetListed(const std::wstring& exe, bool on, std::string& msg);

    // Starts AstraDepth3D where it is not running.
    bool Start(std::string& msg);

    // The PC's own built-in screen, as Windows has it now. False: none, or more than one.
    bool FindDisplay(RECT& out);

    // The administrator run's side: StereoLoom.exe --astradepth add|remove "<folder>\<program>.exe".
    // Returns the process's exit code; -1 when the command line is not this.
    int RunElevatedPart(const char* cmdLine);
}
