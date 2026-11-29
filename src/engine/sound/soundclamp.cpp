// soundclamp.cpp: the two clamps the sound code calls, kept out of line.
//
// Original path: not known (provisional). The executable has them at the
// start of the sound unit, 0x46aa90 (a float) and 0x46aae0 (a double), in
// front of Sound::contains (0x46ab30), and Sound::update and
// Sound::clampFadeTime call them. They are the instances of Clamp
// (engine/core/clamp.h) for a float and for a double. They are defined here
// rather than in sound.cpp so that the compiler cannot inline them at their
// call sites: the executable calls them out of line, and with the definition
// in the same file this compiler inlines them (same 0.80 instead of 0.97 for
// Sound::update). The split is ours; the instances belong to the sound unit.

#include <stddef.h>

// 0x46aa90
// The value, or the nearer bound when it is outside them.
float FUN_0046aa90(const float &value, const float &minimum, const float &maximum)
{
    if (value < minimum)
        return minimum;
    if (maximum < value)
        return maximum;
    return value;
}

// 0x46aae0
double FUN_0046aae0(const double &value, const double &minimum, const double &maximum)
{
    if (value < minimum)
        return minimum;
    if (maximum < value)
        return maximum;
    return value;
}
