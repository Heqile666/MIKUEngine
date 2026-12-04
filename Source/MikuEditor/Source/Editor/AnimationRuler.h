#pragma once

namespace MIKU
{
    struct AnimationFrameGrid;
    struct BoneTrack;

    // Returns true when the user seeks. A key marker retains its authored time on any frame grid.
    bool DrawAnimationRuler(const char* id, const AnimationFrameGrid& grid, const BoneTrack* track,
        bool snapFrames, float& time);
}
