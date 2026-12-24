// AstraLink.h -- the abxylute 3D One's 3D, on and off, by way of AstraDepth3D's own
// local interface: a WebSocket on this PC (ws://127.0.0.1:20650) that its launcher
// uses too. Text messages, JSON:
//   to it:    {"Query3DStatus":1}               is the 3D on?
//             {"GlobalOpen":1}, {"GlobalOpen":0}   turn it on (or, on already, look at the
//                                              picture again), off
//   from it:  "Cmd":1001, "InterWaveRet":1 or 0   the answer
//             "Cmd":1002, "Status":1 or 0         to all, whenever it goes on or off
// Not documented: as found in AstraDepth3D 1.1.29.138 (abxylute's download page). It has
// messages that write the screen's calibration as well; nothing here goes near those.
#pragma once

namespace srw::AstraLink
{
    enum class Weave { Unknown, Off, On };   // (Unknown: not connected)

    // Keep connected while wanted (tried again every 2 s), on a thread of its own.
    void Want(bool on);
    // Whether AstraDepth3D's 3D is on, as it last said.
    Weave State();
    // Asks for it on or off; State tells what came of it. Returns at once.
    void Switch(bool on);
}
