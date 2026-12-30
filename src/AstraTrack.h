// AstraTrack.h -- the viewer's head on the abxylute 3D One, from the eye tracking of the
// AstraDepth3D that comes with it (AstraDepth.h).
//
// Its camera program (eyetracking\FaceTracking.exe) puts where the eyes are into memory
// shared by its library, FaceTrackingManagerService.dll, for AstraDepth3D to weave by.
// Here that library is loaded as it is installed, and asked for the same
// (ISimpleFaceTracking::GetPosition, which only reads those numbers). The camera is never
// opened, started or stopped from here: it runs while AstraDepth3D's 3D is on, and so
// does this.
//
// There is one point, the middle between the eyes, and whether a face is seen: nothing of
// how the head is turned or tilted. (As found in version 1.1.29.138; the axes as its own
// face detector gives them for test pictures.)
#pragma once

namespace srw::AstraTrack
{
    // AstraDepth3D's tracking is on this PC, and could be loaded.
    bool Available();

    // Where the head is, in mm from the screen: x right, y up, z towards the viewer, as
    // SRWeaver::GetHeadPose has it; steadied a little. False: nobody seen, or the camera
    // is off (the 3D is).
    bool GetHead(double mm[3]);
}
