// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#pragma once

#include "Config.hpp"
#include <raylib.h>

struct Profile {
    const char* name;
    const char* perk;
    const char* flaw;
    config::Ratings stats;
    Color body, wings, scarf;
    float span, head, beak;
};

inline constexpr Profile birds[]{
    {"Blizzard", "Steady in crashes", "Slow to build speed",
     {3,2,4,3,3,5,Species::Owl}, {255,245,221,255},{132,202,255,255},{249,66,65,255}, .67f,.39f,.14f},
    {"Razor", "Fast on straights", "Wide turns",
     {5,4,2,2,3,3,Species::Falcon}, {255,96,66,255},{93,38,138,255},{255,199,67,255}, 1.29f,.245f,.39f},
    {"Titan", "Large boost tank", "Slow acceleration",
     {4,1,3,5,2,4,Species::Eagle}, {255,191,65,255},{155,57,36,255},{255,241,191,255}, 1.45f,.33f,.43f},
    {"Splash", "50% stronger ring boost", "Timed items last 25% less",
     {3,4,4,3,3,2,Species::Kingfisher}, {37,234,222,255},{18,99,209,255},{255,99,68,255}, 1.04f,.27f,.81f},
    {"Zippy", "Sharp turns", "Low top speed",
     {1,4,5,3,4,2,Species::Sparrow}, {255,193,134,255},{211,74,57,255},{152,240,165,255}, .69f,.235f,.12f},
    {"Buzz", "Quickest acceleration", "Hits slow you down more",
     {3,5,5,2,2,1,Species::Hummingbird}, {150,255,89,255},{14,163,161,255},{247,55,141,255}, .85f,.2f,.84f},
    {"Shade", "Fast drift charge", "Dirt lasts 50% longer",
     {3,3,4,2,5,3,Species::Raven}, {91,69,126,255},{40,26,82,255},{215,96,255,255}, 1.22f,.29f,.42f},
    {"Blaze", "Speed burst after a hit", "Lower cruising speed",
     {2,4,3,3,4,3,Species::Phoenix}, {255,138,34,255},{235,38,54,255},{255,242,88,255}, 1.25f,.27f,.29f},
    {"Glider", "Highest top speed", "Slowest turns",
     {5,2,1,3,3,4,Species::Albatross}, {255,241,193,255},{36,115,173,255},{249,89,53,255}, 1.79f,.24f,.54f},
    {"Chunk", "Largest boost tank", "Slow boost recharge",
     {3,2,3,5,2,5,Species::Pelican}, {255,237,205,255},{228,129,112,255},{35,205,188,255}, 1.13f,.315f,.79f},
};
inline constexpr int birdCount = sizeof(birds)/sizeof(birds[0]);
