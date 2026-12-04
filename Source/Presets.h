#pragma once
#include <array>

namespace surface
{
struct Preset { const char* name; float rise, clarity, width; };
inline constexpr std::array<const char*, 5> categories {
    "Icebreak", "Vocals", "Drums & Bass", "Melody & Texture", "Transitions"
};
inline constexpr std::array<Preset, 50> presets {{
    {"ICEBREAK",           52, 35, 75},
    {"Thin Ice",           64, 21, 69},
    {"First Light",        75, 31, 82},
    {"Blue Shelf",         61, 43, 74},
    {"Soft Breakthrough",  70, 18, 83},
    {"Cold Water",         41, 27, 61},
    {"White Drift",        83, 36, 90},
    {"Ice Horizon",        91, 23, 99},
    {"Glass Opening",      78, 57, 78},
    {"Still Surface",     100,  0, 75},

    {"Under the Lead",     46, 22, 59},
    {"Radio to Room",      57, 54, 74},
    {"Close Breath",       80, 14, 53},
    {"Distant Doubles",    62, 33, 91},
    {"Frosted Adlibs",     53, 49, 98},
    {"Silent Verse",       35, 15, 45},
    {"Vocal Thaw",         72, 39, 68},
    {"Open Hook",          95, 29, 86},
    {"Far Whisper",       67, 63, 95},
    {"Clear Centre",      100, 42, 28},

    {"Wrapped Kick",       33,  9, 15},
    {"Under the Break",    49, 23, 48},
    {"Soft Top Loop",      65,  8, 63},
    {"Cracked Hats",       83, 52, 81},
    {"Percussion Lift",    76, 43, 94},
    {"Floor Level",        54,  3,  0},
    {"808 Window",         69, 16, 20},
    {"Breakbeat Air",      88, 40, 84},
    {"Dry-ish Drum Top",   96, 13, 75},
    {"Wide Percussion",    93, 34, 100},

    {"Felt Through Ice",   50, 16, 66},
    {"Guitar Frost",       58, 38, 90},
    {"Coral Keys",         71, 33, 87},
    {"Frozen Arp",        60, 68, 96},
    {"Warm Rhodes",       79, 10, 78},
    {"Narrow Strings",    81, 19, 34},
    {"Aurora Pad",        84, 51, 100},
    {"Snowfield",         90, 38, 93},
    {"Soft Focus Pluck",  63, 25, 68},
    {"Glacial Glass",     97, 57, 96},

    {"Below the Line",     0, 10, 48},
    {"Deep Start",        11, 25, 63},
    {"Verse to Air",      28, 31, 70},
    {"Pre-Drop Tunnel",   19,  3, 36},
    {"First Crack",       38, 62, 87},
    {"Half Ascent",       50, 48, 80},
    {"Breaking Point",    73, 56, 89},
    {"Sudden Daylight",   92, 48, 94},
    {"Wide Reveal",      100, 22, 100},
    {"Full Breach",      100, 74, 91}
}};

constexpr bool validPresets()
{
    for (std::size_t i = 0; i < presets.size(); ++i)
    {
        const auto& p = presets[i];
        if (p.rise < 0 || p.rise > 100 || p.clarity < 0 || p.clarity > 100
            || p.width < 0 || p.width > 100)
            return false;
        for (std::size_t j = 0; j < i; ++j)
            if (p.rise == presets[j].rise && p.clarity == presets[j].clarity
                && p.width == presets[j].width)
                return false;
    }
    return presets.size() == categories.size() * 10;
}
static_assert(validPresets());
}
