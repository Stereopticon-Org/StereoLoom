// AstraDepth.h -- the abxylute 3D One (the glasses-free 3D Windows handheld; the
// "Sunday Dragon 3D One" in China), by way of AstraDepth3D, the program that comes
// with it. (DIGIERA's HoloMax has the same screen and the same program.)
//
// The screen has no open interface for its lens or its eye tracking: AstraDepth3D
// is what weaves for it. It takes what fills the screen, and draws it woven on top.
// So Stereo Loom draws half side by side (left | right, each eye half the width)
// over the whole screen (DisplayOutput::AstraDepth) and leaves the weave to it. A
// flat picture AstraDepth3D makes 3D by AI instead.
//
// None of this is documented, but for its manual: a side by side picture in full
// screen becomes 3D with the 3D switch, anything else is made 3D by AI. The rest is as
// found in AstraDepth3D 1.1.29.138, from abxylute's download page:
//   - it weaves the whole of the main screen, as a screen capture has it;
//   - its 3D comes on only with a window over all of that screen, the taskbar not in
//     sight, and goes off again when another window comes over it;
//   - side by side or flat is settled once, when the 3D goes on (or is asked for again):
//     by gamelist.json, the list beside AstraDepth3D.exe ("type" 1 side by side, 2 made
//     3D by AI; read when it starts), going by the program whose window is uppermost --
//     Stereo Loom's own, on this output -- and by the look of the picture for one that
//     is not on it (what is in the two halves has to match). Ctrl+T turns it over.
//     There is no other layout: not top and bottom. Which it was is in its log.
// So nothing on that list has to be changed; the panel's Force Side by Side puts
// Stereo Loom there, for when the look of it is not enough (SetListed).
//
// Its 3D is turned on and off, and asked about, over its local interface: AstraLink.h.
//
// The list, and Ctrl+Up for its 3D on and off, were worked out before that by nautymac,
// for Flato3D and OnePad. Both MIT, see THIRD_PARTY_NOTICES.txt:
//   https://github.com/nautymac/Flato3D-SR   https://github.com/nautymac/OnePad
// Nothing of AstraDepth3D's is included, or changed beyond that list.
#pragma once

#include <windows.h>
#include <string>
#include <vector>

namespace srw::AstraDepth
{
    // AstraDepth3D.exe is in Program Files.
    bool Installed();
    // ... its folder (empty: not there).
    std::wstring Folder();
    // ... and running now.
    bool Running();

    // How the list has a program (its whole path): not there, side by side, or
    // something else. NoList: AstraDepth3D is not here, or its list can't be read.
    enum class Listing { NoList, NotListed, SideBySide, Other };
    Listing ListingOf(const std::wstring& exe);

    // This program's own path.
    std::wstring OwnExe();
    std::string  FileName(const std::wstring& exe);   // (for the user: "Game.exe")

    // Puts programs (whole paths) on the list as side by side, or takes them off, then
    // has AstraDepth3D read the list again by closing and starting it. The list is in
    // Program Files, so Stereo Loom runs itself once as administrator to do just
    // this (Windows asks the user); gamelist.json is copied beside itself first
    // (gamelist.json.stereoloom-backup, the first time only). A program the list
    // already has as something else is left as it is, except Stereo Loom itself.
    // Waits for the answer: not for the window's own thread. msg: what happened,
    // for the user.
    bool SetListed(const std::vector<std::wstring>& exes, bool on, std::string& msg);

    // Starts AstraDepth3D where it is not running.
    bool Start(std::string& msg);

    // The PC's own built-in screen, as Windows has it now. False: none, or more than one.
    bool FindDisplay(RECT& out);

    // Presses AstraDepth3D's own Ctrl+Up: its 3D on, or off where it is on (AstraLink tells
    // which it is). The 3D turned on this way is not tied to any window: a menu or the
    // taskbar over the picture does not end it, as it does the 3D asked for over its
    // interface. False: not now, a Ctrl, Alt, Shift or Windows key is being held.
    bool PressCtrlUp();

    // What AstraDepth3D took the picture for when its 3D went on, from its own log
    // (logs\Interwave-<date>.log, "check stereo format:True"). FollowLog: from now on;
    // false: the log can't be read. Took: the last it said since.
    enum class Verdict { NotYet, SideBySide, Flat };
    bool FollowLog();
    Verdict Took();

    // Keeps AstraDepth3D's eye tracking light out of sight: the small green or orange mark
    // at the top of the screen while its 3D is on ("too close", "too far"). It has no
    // setting for it, but it is a window of its own, made anew each time the 3D goes on,
    // so it is hidden as it comes up. AstraDepth3D runs as administrator, and Windows
    // lets only another administrator's program hide its windows: so Stereo Loom runs
    // itself once more as that (Windows asks the user), to do this alone until it is
    // turned off or Stereo Loom ends. Waits for the answer: not for the window's own
    // thread. False, with why in msg: it is not hidden.
    bool HideLight(bool hide, std::string& msg);

    // The administrator run's side: StereoLoom.exe --astradepth add|remove "<folder>\<program>.exe" ...
    // or --astradepth nolight <the asking Stereo Loom's process>.
    // Returns the process's exit code; -1 when the command line is not this.
    int RunElevatedPart(const char* cmdLine);
}
