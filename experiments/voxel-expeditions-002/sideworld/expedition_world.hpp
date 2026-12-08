#pragma once
// Authored successor stages. Geometry is generated directly into the sole packed
// occupancy arena; these bounded recipes are flash data, not resident worlds.
#include "sideworld.hpp"
#include <algorithm>

namespace tangents::sideworld {
namespace expedition {
struct Knot { int x, y; };
template <std::size_t N> inline int profile(const std::array<Knot, N>& points, int x) {
    if (x <= points.front().x) return points.front().y;
    for (std::size_t i = 1; i < N; ++i) if (x < points[i].x) {
        const Knot a = points[i - 1], b = points[i];
        return a.y + (x - a.x) * (b.y - a.y) / (b.x - a.x);
    }
    return points.back().y;
}
inline int floor(uint8_t scene, int x) {
    if (scene == 3) return profile(std::array<Knot, 11>{{{0,78},{32,78},{80,62},{120,62},{168,78},{248,78},{300,66},{352,66},{400,56},{440,66},{480,66}}}, x);
    if (scene == 4) return profile(std::array<Knot, 10>{{{0,70},{40,70},{96,86},{200,86},{256,76},{300,76},{352,86},{416,86},{464,66},{512,66}}}, x);
    if (scene == 5) return profile(std::array<Knot, 9>{{{0,76},{72,76},{96,88},{160,88},{216,76},{280,76},{336,64},{400,64},{448,64}}}, x);
    if (scene == 6) return profile(std::array<Knot, 10>{{{0,54},{110,54},{150,60},{200,54},{260,54},{310,48},{360,48},{416,58},{480,58},{512,58}}}, x);
    return x < 432 ? 80 : x < 472 ? 80 - (x - 432) / 4 : 70;
}
inline bool brokenSpan(uint8_t scene, int x) {
    return scene == 6 && ((x >= 140 && x < 146) || (x >= 310 && x < 316));
}
inline void ladder(World& world, int x, int top, int bottom) {
    // Three passable cells wide. The upper two rows protrude above the deck so
    // a normal one-contact climb can emerge beside the opening without a warp.
    world.rectangle(x, top - 2, x + 3, bottom, LadderMaterial);
}
inline void platform(World& world, int x0, int y, int x1, uint8_t material = 6) {
    world.rectangle(x0, y, x1, y + 2, material);
}
inline void generate(World& world, uint8_t scene, uint32_t seed) {
    const auto& layout = expeditionLayout(scene);
    world.configure(layout.width, MaxWorldHeight);
    for (int x = 0; x < world.width(); ++x) {
        const int surface = floor(scene, x);
        if (scene == 6) {
            world.rectangle(x, 84, x + 1, MaxWorldHeight, 1);
            world.set(x, 84, 2);
            if (!brokenSpan(scene, x)) {
                world.rectangle(x, surface, x + 1, surface + 2, 6);
                world.set(x, surface, 2);
            }
        } else {
            for (int y = surface; y < MaxWorldHeight; ++y) {
                const unsigned vein = unsigned(x * 19 + y * 31) ^ seed;
                world.set(x, y, y == surface ? 2 : y < surface + 3 ? 3 :
                          ((vein % 113u) == 0 ? 5 : uint8_t(1 + ((y / 6 + x / 41) & 1) * 3)));
            }
        }
    }
    if (scene == 3) {
        // Vast hanging mineral roof, with a real lower passage and an upper
        // switch gallery reached by a ladder. Backtracking left finds an archive.
        world.rectangle(94, 31, 172, 36, 4);
        world.rectangle(101, 36, 108, 51, 1);
        world.rectangle(139, 36, 150, 54, 5);
        platform(world, 187, 52, 224, 4);
        ladder(world, 204, 52, 78);
        // Needle colonnade above the later terraced pass (all actual geometry).
        for (int x : {288, 326, 364, 418}) {
            const int ground = floor(scene, x);
            world.rectangle(x, 21, x + 4, ground - 7, 4);
            world.rectangle(x - 3, 18, x + 7, 22, 5);
        }
        world.rectangle(267, 46, 282, 49, 4);
    } else if (scene == 4) {
        // Continuous vaulted ceiling, real fungal caps and a raised archive shelf.
        for (int x = 0; x < world.width(); ++x) {
            const int bottom = 17 + (x / 31 % 4) * 2;
            world.rectangle(x, 0, x + 1, bottom, 1);
            world.rectangle(x, bottom - 2, x + 1, bottom, 4);
        }
        for (int x : {54, 91, 210, 282, 359, 438}) {
            const int foot = floor(scene, x);
            world.rectangle(x, 23, x + 3, foot - 7, 3);
            world.rectangle(x - 5, foot - 10, x + 8, foot - 7, 6);
        }
        platform(world, 126, 48, 180, 6);
        ladder(world, 146, 48, 86);
        // Shallow liquid is passable material 10; collision never treats the
        // rendered water as a wall. The depth is <= one body height, no swimming.
        for (int x = 98; x < 126; ++x) world.rectangle(x, 85, x + 1, 86, ShallowWaterMaterial);
        for (int x = 365; x < 405; ++x) world.rectangle(x, 85, x + 1, 86, ShallowWaterMaterial);
        world.rectangle(326, 46, 347, 50, 4);
    } else if (scene == 5) {
        // A 48-cell shaft divides the foundry floor from the upper machine deck.
        platform(world, 88, 40, 214, 6);
        ladder(world, 122, 40, 88);
        ladder(world, 198, 40, floor(scene, 198));
        for (int x : {28, 72, 264, 312, 370, 414}) {
            const int foot = floor(scene, x);
            world.rectangle(x, 17, x + 2, foot - 9, 3);
            world.rectangle(x - 4, foot - 12, x + 6, foot - 7, 4);
        }
        world.rectangle(90, 19, 211, 22, 6);
        world.rectangle(151, 22, 156, 32, 7);
        world.rectangle(290, 38, 310, 41, 6);
    } else if (scene == 6) {
        // Main causeway and a complete lower service route share the same cells.
        // Missing either gap is recoverable by walking the lower path and climbing.
        ladder(world, 181, floor(scene, 181), 84);
        ladder(world, 350, floor(scene, 350), 84);
        for (int x : {36, 90, 215, 276, 396, 455}) {
            world.rectangle(x, 12, x + 3, 29, 4);
            world.rectangle(x - 3, 10, x + 6, 14, 5);
        }
        world.rectangle(20, 72, 73, 75, 4);
        world.rectangle(242, 70, 281, 73, 4);
    } else {
        // The final vault has two independently gated mezzanines and two real
        // climb-and-return loops. The final core remains behind both circuits.
        world.rectangle(0, 0, world.width(), 16, 4);
        platform(world, 96, 46, 210, 6);
        platform(world, 302, 38, 407, 6);
        ladder(world, 136, 46, 80);
        ladder(world, 344, 38, 80);
        for (int x : {38, 72, 260, 289}) {
            world.rectangle(x, 16, x + 6, 59, 4);
            world.rectangle(x - 3, 54, x + 9, 60, 6);
        }
        world.rectangle(449, 16, 453, 49, 3);
        world.rectangle(469, 16, 473, 44, 3);
        world.rectangle(480, 28, 498, 32, 5);
        world.rectangle(486, 32, 492, 47, 4);
    }
    for (unsigned i = 0; i < layout.mechanismCount; ++i) {
        const auto& m = layout.mechanisms[i];
        world.rectangle(m.gateX, m.gateY, m.gateX + m.gateWidth, m.gateY + m.gateHeight, 8);
    }
    world.setExitGate(scene, true);
}
} // namespace expedition

const ExpeditionLayout& expeditionLayout(uint8_t scene) {
    static const std::array<ExpeditionLayout, 5> stages{{
        {"GLASS STRATA", "CLIMB THE GALLERY - OPEN THE MINERAL PASS", 480, 5,78,472,66, 2,1,3,
         {{{105.5f,61},{402.5f,55},{0,0},{0,0}}},
         {{{215.5f,51,230,28,2,50},{}}},
         {{{192.5f,51},{335.5f,65},{451.5f,65},{0,0}}}},
        {"FUNGAL AQUEDUCT", "FIND THE HIGH SPORE RELAY AND THE DRAIN LEVER",512,5,70,504,66,2,1,3,
         {{{164.5f,47},{408.5f,85},{0,0},{0,0}}},
         {{{246.5f,77,320,18,2,61},{}}},
         {{{132.5f,47},{376.5f,85},{480.5f,65},{0,0}}}},
        {"COUNTERWEIGHT WORKS", "CLIMB THE MACHINE SHAFT - RESTORE THE UPPER BUS",448,5,76,440,64,3,1,3,
         {{{55.5f,75},{175.5f,39},{366.5f,63},{0,0}}},
         {{{190.5f,39,238,0,2,76},{}}},
         {{{101.5f,39},{110.5f,87},{322.5f,66},{0,0}}}},
        {"AURORA CAUSEWAY", "CROSS THE HIGH ROAD OR EXPLORE THE LOWER WAY",512,5,54,504,58,3,0,3,
         {{{104.5f,53},{240.5f,53},{470.5f,57},{0,0}}},
         {{{},{}}},
         {{{160.5f,83},{333.5f,83},{399.5f,54},{0,0}}}},
        {"LANTERN ENGINE VAULT", "RESTORE BOTH MEZZANINES - REACH THE LANTERN CORE",512,5,80,504,70,1,2,4,
         {{{483.5f,69},{0,0},{0,0},{0,0}}},
         {{{176.5f,45,225,30,2,50},{368.5f,37,430,0,2,80}}},
         {{{112.5f,45},{194.5f,45},{316.5f,37},{389.5f,37}}}}
    }};
    return stages[scene >= 3 && scene < 8 ? scene - 3 : 0];
}
} // namespace tangents::sideworld
