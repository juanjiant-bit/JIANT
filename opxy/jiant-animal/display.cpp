// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The animal seen by its heat: its outline cold, the warmth inside going to whatever it calls with, its legs on the floor, and the call going out of it in rings.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantanimal {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kG = 4;
constexpr opxy::u32 kL = 8;
constexpr opxy::u32 kR = 26;
constexpr opxy::u32 kD = 28;
constexpr opxy::u32 kH = 40;
constexpr opxy::u32 kM = 57;
static constexpr const char* kNames[] = {"CRICKET", "TREE CRICKET", "KATYDID", "CICADA", "TREE FROG", "TOAD", "BULLFROG", "WOODPECKER", "CANARY", "CARDINAL", "DOVE", "OWL", "PEEPER", "BAT", "CMOS BIRD", "CMOS MONKEY", "CMOS BUG", "MOSQUITO", "BEE", "DOG", "WOLF", "LION", "PURR", "WHALE"};
static constexpr opxy::i16 kBody[6][64][2] = {{{460, -20}, {464, -41}, {463, -64}, {458, -85}, {450, -105}, {439, -121}, {424, -134}, {406, -144}, {384, -151}, {361, -157}, {336, -160}, {310, -160}, {283, -156}, {253, -152}, {223, -149}, {193, -151}, {163, -158}, {133, -168}, {102, -178}, {67, -187}, {27, -191}, {-18, -193}, {-67, -193}, {-118, -190}, {-169, -185}, {-219, -176}, {-269, -164}, {-320, -148}, {-369, -130}, {-416, -111}, {-460, -90}, {-508, -65}, {-554, -39}, {-592, -12}, {-616, 11}, {-619, 29}, {-605, 44}, {-576, 56}, {-539, 66}, {-496, 76}, {-452, 86}, {-398, 96}, {-338, 105}, {-277, 113}, {-217, 119}, {-162, 122}, {-106, 124}, {-51, 124}, {1, 122}, {50, 120}, {93, 118}, {132, 114}, {168, 110}, {202, 105}, {235, 101}, {267, 98}, {298, 96}, {327, 94}, {354, 90}, {378, 81}, {400, 66}, {420, 47}, {438, 25}, {451, 2}}, {{0, -200}, {39, -209}, {78, -229}, {114, -255}, {142, -285}, {166, -321}, {189, -352}, {218, -368}, {252, -372}, {285, -368}, {308, -352}, {324, -324}, {334, -289}, {341, -253}, {339, -218}, {334, -181}, {340, -140}, {365, -93}, {401, -42}, {435, 10}, {461, 61}, {484, 114}, {499, 163}, {498, 204}, {486, 239}, {462, 267}, {422, 286}, {364, 295}, {296, 298}, {226, 301}, {153, 305}, {76, 309}, {0, 310}, {-76, 309}, {-153, 305}, {-226, 301}, {-296, 298}, {-364, 295}, {-422, 286}, {-462, 267}, {-486, 239}, {-498, 204}, {-499, 163}, {-484, 114}, {-461, 61}, {-435, 10}, {-401, -42}, {-365, -93}, {-340, -140}, {-334, -181}, {-339, -218}, {-341, -253}, {-334, -289}, {-324, -324}, {-308, -352}, {-285, -368}, {-252, -372}, {-218, -368}, {-189, -352}, {-166, -321}, {-142, -285}, {-114, -255}, {-78, -229}, {-39, -209}}, {{660, -220}, {635, -233}, {573, -243}, {502, -254}, {450, -270}, {426, -292}, {416, -319}, {407, -347}, {390, -370}, {361, -390}, {325, -409}, {287, -423}, {250, -430}, {214, -429}, {178, -422}, {143, -409}, {110, -390}, {82, -363}, {58, -329}, {32, -293}, {0, -260}, {-38, -232}, {-81, -205}, {-128, -178}, {-180, -150}, {-237, -119}, {-298, -88}, {-365, -54}, {-440, -20}, {-535, 18}, {-645, 59}, {-748, 98}, {-820, 130}, {-859, 155}, {-875, 174}, {-869, 189}, {-840, 200}, {-778, 203}, {-688, 200}, {-588, 197}, {-500, 200}, {-429, 214}, {-365, 234}, {-303, 255}, {-240, 270}, {-174, 279}, {-108, 286}, {-42, 287}, {20, 280}, {80, 264}, {139, 241}, {193, 212}, {240, 180}, {278, 142}, {309, 99}, {336, 53}, {360, 10}, {377, -33}, {388, -76}, {402, -117}, {430, -150}, {487, -174}, {562, -192}, {630, -206}}, {{580, -220}, {522, -235}, {464, -249}, {406, -264}, {348, -278}, {340, -332}, {340, -391}, {289, -400}, {229, -400}, {169, -400}, {109, -400}, {50, -400}, {40, -350}, {40, -290}, {40, -230}, {40, -171}, {-9, -160}, {-69, -160}, {-129, -160}, {-189, -160}, {-248, -160}, {-308, -160}, {-366, -171}, {-420, -195}, {-475, -219}, {-530, -243}, {-585, -267}, {-640, -291}, {-660, -263}, {-660, -203}, {-660, -143}, {-660, -83}, {-660, -23}, {-660, 36}, {-604, 47}, {-545, 54}, {-486, 62}, {-426, 69}, {-367, 77}, {-340, 113}, {-340, 172}, {-340, 232}, {-308, 260}, {-248, 260}, {-188, 260}, {-129, 260}, {-69, 260}, {-9, 260}, {51, 260}, {111, 260}, {170, 260}, {220, 250}, {220, 190}, {220, 130}, {220, 71}, {220, 11}, {220, -49}, {269, -60}, {329, -60}, {340, -108}, {348, -162}, {406, -176}, {464, -191}, {522, -205}}, {{660, -120}, {661, -149}, {653, -181}, {631, -209}, {588, -227}, {528, -240}, {474, -258}, {436, -288}, {405, -324}, {375, -356}, {342, -375}, {308, -385}, {276, -404}, {245, -453}, {216, -523}, {187, -568}, {157, -553}, {127, -496}, {98, -427}, {73, -366}, {52, -301}, {29, -238}, {3, -186}, {-22, -139}, {-60, -101}, {-123, -78}, {-210, -69}, {-303, -64}, {-388, -55}, {-474, -48}, {-550, -33}, {-607, 0}, {-648, 51}, {-673, 109}, {-682, 170}, {-674, 240}, {-650, 304}, {-611, 344}, {-553, 362}, {-484, 364}, {-412, 354}, {-334, 321}, {-252, 284}, {-175, 268}, {-99, 274}, {-27, 289}, {38, 305}, {95, 330}, {146, 351}, {190, 345}, {228, 304}, {259, 246}, {284, 190}, {295, 130}, {303, 71}, {324, 25}, {365, -6}, {415, -27}, {465, -41}, {517, -46}, {570, -44}, {612, -51}, {638, -69}, {653, -93}}, {{640, 20}, {640, -23}, {628, -69}, {604, -113}, {570, -151}, {526, -181}, {469, -205}, {404, -223}, {336, -235}, {269, -243}, {200, -244}, {129, -241}, {57, -231}, {-14, -216}, {-87, -192}, {-160, -160}, {-231, -128}, {-296, -101}, {-355, -79}, {-410, -56}, {-460, -40}, {-506, -37}, {-546, -54}, {-580, -92}, {-610, -139}, {-640, -182}, {-675, -209}, {-720, -231}, {-767, -246}, {-804, -249}, {-821, -237}, {-807, -204}, {-774, -154}, {-739, -98}, {-720, -46}, {-732, 2}, {-766, 53}, {-802, 99}, {-821, 132}, {-807, 143}, {-766, 132}, {-711, 109}, {-653, 87}, {-606, 79}, {-566, 77}, {-529, 80}, {-487, 87}, {-436, 101}, {-374, 125}, {-305, 158}, {-231, 191}, {-155, 216}, {-78, 231}, {3, 240}, {85, 243}, {164, 242}, {241, 237}, {317, 228}, {392, 215}, {458, 197}, {514, 173}, {560, 140}, {598, 102}, {626, 61}}};
static constexpr opxy::i16 kWing[6][64][2] = {{{100, -160}, {102, -173}, {97, -190}, {84, -209}, {67, -231}, {45, -254}, {21, -276}, {-5, -299}, {-31, -319}, {-57, -338}, {-81, -354}, {-108, -371}, {-137, -387}, {-168, -402}, {-199, -417}, {-231, -430}, {-264, -441}, {-298, -451}, {-331, -458}, {-364, -463}, {-401, -466}, {-440, -467}, {-480, -466}, {-519, -463}, {-557, -460}, {-593, -455}, {-624, -449}, {-650, -443}, {-671, -436}, {-689, -428}, {-704, -418}, {-715, -408}, {-724, -396}, {-729, -384}, {-731, -372}, {-729, -359}, {-724, -347}, {-716, -335}, {-702, -322}, {-684, -309}, {-662, -295}, {-638, -281}, {-610, -267}, {-581, -253}, {-551, -240}, {-521, -228}, {-491, -217}, {-460, -206}, {-426, -195}, {-391, -184}, {-354, -174}, {-317, -165}, {-280, -156}, {-244, -149}, {-209, -143}, {-175, -140}, {-140, -137}, {-102, -134}, {-64, -133}, {-26, -133}, {10, -135}, {42, -138}, {69, -143}, {89, -150}}, {{0, 40}, {18, 40}, {37, 41}, {56, 42}, {75, 44}, {93, 46}, {111, 50}, {126, 54}, {140, 60}, {152, 67}, {163, 75}, {174, 85}, {182, 95}, {190, 106}, {195, 117}, {199, 129}, {200, 140}, {199, 152}, {195, 165}, {190, 179}, {182, 193}, {174, 207}, {163, 219}, {152, 231}, {140, 240}, {126, 248}, {111, 254}, {93, 259}, {75, 263}, {56, 266}, {37, 268}, {18, 270}, {0, 270}, {-18, 270}, {-37, 268}, {-56, 266}, {-75, 263}, {-93, 259}, {-111, 254}, {-126, 248}, {-140, 240}, {-152, 231}, {-163, 219}, {-174, 207}, {-182, 193}, {-190, 179}, {-195, 165}, {-199, 152}, {-200, 140}, {-199, 129}, {-195, 117}, {-190, 106}, {-182, 95}, {-174, 85}, {-163, 75}, {-152, 67}, {-140, 60}, {-126, 54}, {-111, 50}, {-93, 46}, {-75, 44}, {-56, 42}, {-37, 41}, {-18, 40}}, {{40, -160}, {29, -163}, {18, -163}, {4, -159}, {-10, -154}, {-26, -146}, {-42, -138}, {-61, -129}, {-80, -120}, {-101, -110}, {-124, -99}, {-148, -87}, {-174, -74}, {-200, -60}, {-227, -46}, {-253, -33}, {-280, -20}, {-309, -7}, {-341, 6}, {-375, 19}, {-409, 32}, {-440, 45}, {-467, 58}, {-488, 69}, {-500, 80}, {-504, 90}, {-501, 99}, {-492, 107}, {-479, 115}, {-462, 122}, {-442, 129}, {-421, 135}, {-400, 140}, {-376, 145}, {-348, 150}, {-318, 155}, {-285, 159}, {-252, 162}, {-219, 163}, {-188, 163}, {-160, 160}, {-134, 155}, {-108, 148}, {-83, 139}, {-59, 129}, {-36, 117}, {-15, 105}, {4, 93}, {20, 80}, {34, 67}, {46, 53}, {56, 38}, {64, 22}, {70, 7}, {75, -9}, {78, -25}, {80, -40}, {80, -56}, {79, -74}, {76, -92}, {71, -110}, {65, -127}, {58, -141}, {50, -153}}, {{0, -120}, {-21, -120}, {-42, -120}, {-64, -120}, {-85, -120}, {-106, -120}, {-127, -120}, {-148, -120}, {-170, -120}, {-191, -120}, {-212, -120}, {-233, -120}, {-254, -120}, {-275, -120}, {-280, -103}, {-280, -82}, {-280, -61}, {-280, -40}, {-280, -19}, {-280, 3}, {-280, 24}, {-280, 45}, {-280, 66}, {-280, 87}, {-280, 109}, {-280, 130}, {-270, 143}, {-249, 150}, {-229, 157}, {-209, 164}, {-189, 170}, {-169, 177}, {-149, 184}, {-129, 190}, {-109, 197}, {-88, 200}, {-67, 200}, {-46, 200}, {-24, 200}, {-3, 200}, {18, 200}, {39, 200}, {60, 200}, {81, 200}, {103, 200}, {120, 196}, {120, 175}, {120, 154}, {120, 133}, {120, 111}, {120, 90}, {120, 69}, {120, 48}, {120, 27}, {120, 5}, {120, -16}, {120, -37}, {120, -58}, {120, -79}, {101, -86}, {80, -93}, {60, -100}, {40, -107}, {20, -113}}, {{60, -340}, {52, -335}, {44, -327}, {35, -317}, {27, -304}, {18, -289}, {10, -273}, {3, -257}, {-4, -240}, {-11, -224}, {-17, -209}, {-22, -196}, {-26, -182}, {-30, -168}, {-34, -154}, {-37, -139}, {-40, -125}, {-42, -111}, {-43, -98}, {-43, -85}, {-43, -74}, {-41, -63}, {-38, -54}, {-33, -45}, {-27, -36}, {-20, -27}, {-12, -20}, {-4, -13}, {5, -7}, {14, -3}, {23, 0}, {32, 1}, {40, 0}, {48, -3}, {57, -8}, {67, -15}, {76, -23}, {86, -33}, {95, -43}, {104, -55}, {112, -67}, {120, -79}, {126, -92}, {132, -104}, {137, -118}, {141, -132}, {145, -148}, {149, -165}, {151, -181}, {153, -198}, {154, -214}, {154, -229}, {153, -243}, {151, -256}, {147, -268}, {142, -279}, {135, -291}, {127, -302}, {118, -312}, {108, -322}, {98, -330}, {88, -336}, {78, -340}, {68, -341}}, {{80, 100}, {83, 108}, {84, 119}, {82, 132}, {78, 148}, {72, 164}, {65, 182}, {57, 200}, {47, 217}, {37, 234}, {27, 250}, {16, 265}, {4, 280}, {-10, 295}, {-25, 311}, {-42, 327}, {-59, 342}, {-76, 357}, {-93, 370}, {-108, 382}, {-123, 391}, {-136, 398}, {-147, 403}, {-158, 405}, {-168, 405}, {-178, 403}, {-187, 399}, {-195, 395}, {-202, 389}, {-208, 382}, {-214, 375}, {-217, 368}, {-220, 360}, {-221, 352}, {-221, 342}, {-219, 332}, {-216, 321}, {-213, 309}, {-208, 297}, {-203, 284}, {-197, 272}, {-191, 260}, {-184, 248}, {-178, 236}, {-171, 224}, {-163, 212}, {-155, 199}, {-147, 186}, {-138, 174}, {-128, 162}, {-118, 150}, {-107, 140}, {-96, 130}, {-84, 122}, {-71, 116}, {-56, 109}, {-39, 104}, {-21, 99}, {-2, 95}, {16, 92}, {33, 90}, {49, 90}, {63, 91}, {73, 95}}};
enum Kind : opxy::u8 { Insect, Frog, Bird, Machine, Beast, Whale };
// each one's kind, how wide and how tall it is made (x 100), how many legs, and what it wears: 1 antennae, 2 a crest, 4 ears, 8 a mane, 16 a sting or a tail
struct Look { opxy::u8 kind, wide, tall, legs, wears; };
static constexpr Look kLooks[24] = {{Insect, 100, 90, 6, 1}, {Insect, 90, 66, 6, 1}, {Insect, 96, 130, 6, 1}, {Insect, 84, 150, 6, 0}, {Frog, 80, 100, 4, 0}, {Frog, 116, 84, 4, 0}, {Frog, 130, 112, 4, 0}, {Bird, 88, 120, 2, 2}, {Bird, 84, 92, 2, 0}, {Bird, 96, 104, 2, 2}, {Bird, 120, 100, 2, 0}, {Bird, 92, 128, 2, 4}, {Frog, 66, 78, 4, 0}, {Bird, 76, 100, 2, 4}, {Machine, 100, 100, 2, 1}, {Machine, 84, 124, 2, 4}, {Machine, 110, 74, 6, 1}, {Insect, 80, 64, 6, 1}, {Insect, 74, 150, 6, 17}, {Beast, 100, 100, 4, 0}, {Beast, 108, 112, 4, 0}, {Beast, 112, 118, 4, 8}, {Beast, 96, 88, 4, 16}, {Whale, 128, 112, 0, 0}};
typedef opxy::draw::Frame<0, 1, 8, 16, 16> HeaderFrame;

inline void display_reset(DisplayState& state) {
    state.level = state.time = 0;
    state.since = 1 << 20;
    for (opxy::u32 k = 0; k < 4; ++k) state.a[k] = 0;
    for (opxy::u32 k = 0; k < 8; ++k) state.bar[k] = 0;
    state.key = 1;
    for (opxy::u32 k = 0; k < 8; ++k) state.glow[k] = 0, state.last[k] = 0;
    state.header.reset();
}

inline void display(DisplayState& s, const opxy::SynthScreenInput& input, Frame& frame) {
    using namespace opxy::draw;
    using opxy::i32;
    using opxy::u32;
    {   // the SDK's two pages, in this screen's own colours: each control its title, its value and a line as long as it
        HeaderFrame top;
        opxy::ui::ParameterHeader<params::kTable>(s.header).draw(input, top, 0);
        for (u32 i = 0; i < 16; ++i) frame.texts[i] = top.texts[i];
        for (u32 i = 12; i < 16; ++i) { frame.texts[i].scale = frame.texts[i].scale * 13 / 16; frame.texts[i].y += unit / 2; }      // the page that waits, smaller
        for (u32 i = 0; i < 4; ++i) opxy::draw::header(frame, i, top.header[i]);
        static constexpr opxy::u8 kHue[4] = {3, 5, 6, 8};
        const i32 page = clamp(s.header.position, 0, unit), dt = clamp(input.elapsed(), 0, 102);
        for (u32 i = 0; i < 8; ++i) {
            const u32 col = i & 3;
            const i32 raw = input.slots()[i], now = raw < 0 ? 0 : raw >> 23, shown_ = i < 4 ? unit - page : page;
            if (s.key == 1) s.last[i] = static_cast<opxy::u8>(now);
            if (s.last[i] != now) { s.last[i] = static_cast<opxy::u8>(now); s.glow[i] = 1024; }
            else s.glow[i] = static_cast<opxy::i16>(s.glow[i] > dt * 2 ? s.glow[i] - dt * 2 : 0);
            const i32 glow = s.glow[i], x = (5 + 120 * static_cast<i32>(col)) * unit, y = i < 4 ? 21 * unit - page * 7 / 2 : 37 * unit + page * 2;
            affine(frame, kH + i, Matrix{unit, 0, 0, 700, x, y}, 1, Paint::fill_and_stroke);
            affine(frame, kH + 8 + i, Matrix{8 + now * 1016 / 255, 0, 0, 800 + shown_ * 5 / 4 + glow * 2, x, y}, glow > 500 ? 13u : shown_ > 400 ? kHue[col] : 14u, Paint::fill_and_stroke);
            // turned, it feeds the drawing: a drop falls from its line to the heart of it
            if (i == col + (page > 512 ? 4u : 0u)) {
                const i32 fall = unit - glow, x0 = x + now * 110 * 4, ease = fall * fall / unit;
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (220 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (130 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
            }
        }
    }
    i32 k[8];
    for (u32 i = 0; i < 8; ++i) { const i32 v = input.slots()[i]; k[i] = v < 0 ? 0 : v >> 23; }
    const auto pick = [&](u32 i, i32 n) { const i32 c = (k[i] * n + n / 2) >> 8; return c < n ? c : n - 1; };
    const i32 elapsed = clamp(input.elapsed(), 0, 102);
    const bool still = input.reducedMotion() != 0;
    const auto notes = input.heldNotes();
    const bool on = !notes || notes.value();
    const bool struck = input.noteStarted();
    if (struck) s.since = 0;
    else if (s.since < 1 << 20) s.since += elapsed;
    if (!still || s.key == 1) ++s.key;
    for (u32 p = 0; p < Frame::path_count; ++p) frame.paths[p].key = s.key;
    const auto follow = [&](i32& value, i32 to, i32 rate) { value += (to - value) * clamp(elapsed * rate, 0, 1024) / 1024; };
    follow(s.level, struck ? 1024 : on ? 820 : 0, struck ? 1024 : on ? 3 : 6);
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    const auto put = [&](u32 p, u32 i, i32 x, i32 y) { frame.paths[p].points[i].x = x * unit / 10; frame.paths[p].points[i].y = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) { affine(frame, p, Matrix{unit, 0, 0, unit, 0, 0}, static_cast<u32>(shade), full ? Paint::fill_and_stroke : Paint::stroke); };
    const auto heat = [](i32 h) { return clamp(2 + h * 7 / 256, 2, 8); };                          // 0 cold .. 255 hot
    const auto flesh_of = [](i32 h) { static constexpr opxy::u8 kFlesh[5] = {9, 10, 11, 12, 15}; return static_cast<i32>(kFlesh[clamp(h * 5 / 256, 0, 4)]); };   // the same, with the dark of it inside
    const auto flesh = [&](u32 p, i32 h) { show(p, flesh_of(h), true); };
    const auto put_node = [&](u32 node, i32 x, i32 y, i32 wide, i32 tall, i32 shade, bool fill) {       // tenths of a pixel; 1024 as authored
        affine(frame, node, Matrix{clamp(wide, 8, 9000), 0, 0, clamp(tall, 8, 9000), x * unit / 10, fit(y) * unit / 10}, static_cast<u32>(shade), fill ? Paint::fill_and_stroke : Paint::stroke);
    };
    const auto dot = [&](u32 i, i32 x, i32 y, i32 r, i32 shade) { put_node(kD + i, x, y, r * 51, r * 51, shade, true); };                 // r in tenths
    const auto oval = [&](u32 i, i32 x, i32 y, i32 rx, i32 ry, i32 shade) { put_node(kR + i, x, y, rx * 128 / 10, ry * 128 / 10, shade, false); };
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
    };
    const auto away = [&](u32 node) { affine(frame, node, Matrix{unit, 0, 0, unit, hidden_x * unit, hidden_y * unit}, 0, Paint::keep); };


    const u32 sp = static_cast<u32>(pick(0, 24));
    const dsp::Animal& a = dsp::K_A[sp];
    const Look& l = kLooks[sp];
    static constexpr i32 kCap[6] = {20000, 20000, 18500, 18500, 14000, 14500};
    const i32 kind = l.kind, beat = s.since < 1 << 20 ? s.since : 0;
    const i32 fast = clamp(a.rate * (64 + k[3]) / 192 + k[2] / 16, 1, 64), pos = beat * fast / 4, syl = pos >> 10, u = pos & 1023;       // its syllables
    const bool sounds = on && syl % (a.on + a.off) < a.on;
    follow(s.a[0], (sounds ? (still ? 700 : u * (unit - u) / 256) : 0) * s.level / unit, 40);
    const i32 loud = s.a[0], cap = kCap[l.kind] / l.tall, want = 150 + (128 - k[1]) / 4, big = want < cap ? want : cap, cx = kind == Whale ? 2350 : 2200, wild = k[2] * loud / unit;
    const i32 hop = kind == Bird ? loud * 50 / unit : kind == Frog ? -loud * 20 / unit : kind == Whale ? sine(t) * 80 / unit : 0;
    const i32 low = 2040 - (l.legs ? (kind == Frog ? 20 : kind == Insect ? 260 : 300) : 560), sunk = kind == Frog ? 31 : kind == Insect ? 12 : kind == Beast ? 38 : 26;
    const i32 cy = low - sunk * big * l.tall / 1000 * 1 - hop;
    const auto X = [&](i32 x) { return cx + x * big / 100 * l.wide / 1000 * 10; };
    const auto Y = [&](i32 y) { return cy + y * big / 100 * l.tall / 1000 * 10; };
    // where the heat goes: the throat, the wings' root, the chest
    static constexpr i32 kHotX[6] = {-60, 0, 180, 60, 170, 400}, kHotY[6] = {-30, 130, -100, 20, 20, 0};
    for (u32 q = 0; q < 3; ++q) {
        static constexpr i32 kSize[3] = {100, 68, 38}, kHeat[3] = {50, 110, 180};
        for (u32 i = 0; i < 64; ++i) {
            i32 x = kBody[kind][i][0], y = kBody[kind][i][1];
            if (kind == Frog && y > -100) x = x * (unit + loud / 6) / unit;
            if (kind == Beast && x > 300 && y > -100) y += loud * 90 / unit * (x - 300) / 320;             // the jaw drops
            if (kind == Bird && x > 420 && y > -230) y += loud * 50 / unit;
            if (q) x = kHotX[kind] + (x - kHotX[kind]) * (kSize[q] + loud / 90) / 100, y = kHotY[kind] + (y - kHotY[kind]) * (kSize[q] + loud / 90) / 100;
            if (wild > 20 && i & 1) x += wild / 9, y += wild / 12;
            if (l.wears & 8 && !q && x > -100 && x < 380 && y < 0) { const i32 m = i & 1 ? 120 + loud / 8 : 0; y -= m; x -= m / 2; }
            put(q, i, X(x), Y(y));
        }
        flesh(q, kHeat[q] + loud / 26);
    }
    const i32 flap = kind == Insect ? (still ? 0 : sine(pos * 3600 / 512) * (200 + loud) / 1224) : kind == Bird ? sine(t * 6) * loud / 2048 : kind == Whale ? sine(t * 3) / 3 : loud / 4;
    for (u32 i = 0; i < 64; ++i) {
        i32 x = kWing[kind][i][0], y = kWing[kind][i][1];
        if (kind == Insect) { const i32 up = 100 - x; y -= up * flap / 2600; }
        else if (kind == Bird) { const i32 up = 80 - x; y -= up * flap / 900; }
        else if (kind == Frog) { const i32 m = 90 + loud / 12; x = x * m / 100; y = 150 + (y - 150) * m / 100; }
        else if (kind == Whale) { y += (y - 100) * flap / 1400; }
        put(3, i, X(x), Y(y));
    }
    flesh(3, kind == Frog ? 210 : 120 + loud / 14);
    // the legs
    static constexpr i32 kLegX[6][6] = {{240, 100, -60, 240, 100, -60}, {400, -400, 440, -440, 0, 0}, {40, -60, 0, 0, 0, 0}, {120, -220, 0, -100, 60, -280}, {170, 70, -440, -540, 0, 0}, {0, 0, 0, 0, 0, 0}};
    for (i32 j = 0; j < 6; ++j) {
        const u32 at = static_cast<u32>(j) * 2;
        if (j >= l.legs) { away(kL + at); away(kL + at + 1); continue; }
        const i32 x = X(kLegX[kind][j]), y = Y(kind == Insect ? 90 : kind == Frog ? 260 : kind == Beast ? 340 : 230), side = kind == Insect ? (j % 3 == 0 ? 160 : j % 3 == 1 ? 40 : -260) + (j > 2 ? 70 : 0) : kind == Frog ? (j & 1 ? -150 : 150) : kind == Bird ? 20 : 0;
        const i32 knee = kind == Insect ? y - (j % 3 == 2 ? 190 : 40) : (y + 2050) / 2, kx = x + side + (kind == Beast || kind == Bird ? -30 : 0);
        seg(at, x, y, kx, knee, heat(64)); seg(at + 1, kx, knee, kind == Frog ? kx + side / 3 : kx + (kind == Insect ? side / 3 : 30), 2055, heat(50));
    }
    // what it wears
    const i32 sway = sine(t * 5) * (20 + loud / 20) / unit;
    if (l.wears & 1) { const i32 hx = kind == Machine ? 200 : 380, hy = kind == Machine ? -400 : -140; seg(12, X(hx), Y(hy), X(hx + 120) + sway, Y(hy - 200), heat(150)); seg(13, X(hx + 50), Y(hy + 10), X(hx + 240) + sway, Y(hy - 120), heat(150)); }
    else if (l.wears & 2) { seg(12, X(200), Y(-380), X(120) + sway, Y(-500), heat(170), 16); seg(13, X(250), Y(-380), X(210) + sway, Y(-520), heat(170), 16); }
    else if (l.wears & 4) { const i32 hx = 190, hy = -370; seg(12, X(hx), Y(hy), X(hx - 30), Y(hy - 170) + sway, heat(120), 13); seg(13, X(hx + 90), Y(hy), X(hx + 110), Y(hy - 150) + sway, heat(120), 13); }
    else { away(kL + 12); away(kL + 13); }
    if (l.wears & 16 || kind == Beast) { const i32 x0 = X(kind == Beast ? -640 : -610), y0 = Y(kind == Beast ? 20 : 20); seg(14, x0, y0, x0 - 170, y0 - 110 - sway * 3, heat(70)); seg(15, x0 - 170, y0 - 110 - sway * 3, x0 - 190 - sway * 2, y0 - 290 - sway * 5, heat(70)); }
    else if (kind == Whale) { const i32 h = 60 + loud / 5; seg(14, X(240), Y(-250), X(200), Y(-250) - h, heat(40), 13); seg(15, X(260), Y(-250), X(310), Y(-250) - h, heat(40), 13); }
    else { away(kL + 14); away(kL + 15); }
    if (sp == 11) { seg(16, X(240), Y(-300), X(330), Y(-270), heat(210)); } else away(kL + 16);
    away(kL + 17);
    // the eyes
    static constexpr i32 kEyeX[6] = {340, 250, 290, 200, 400, 440}, kEyeY[6] = {-70, -290, -300, -280, -240, -40};
    const i32 er = (kind == Frog || sp == 11 ? 30 : 18) + loud / 100;
    const bool shut = on && loud > 900 && kind != Insect;
    for (i32 j = 0; j < 2; ++j) {
        const i32 x = kind == Frog ? (j ? -250 : 250) : kEyeX[kind] - (j ? 110 : 0);
        if (j && kind != Frog && sp != 11) { away(kD + 1); away(kR + 1); continue; }
        oval(static_cast<u32>(j), X(x), Y(kEyeY[kind]), er * 2, er * 2, heat(210));
        put_node(kD + static_cast<u32>(j), X(x) + 6, Y(kEyeY[kind]), er * 51, shut ? 120 : er * 51, 13, true);
    }
    // the call, going out of it
    static constexpr i32 kFromX[6] = {-300, 0, 680, 600, 690, 660}, kFromY[6] = {-380, 150, -210, -190, -60, 20};
    for (i32 j = 0; j < 4; ++j) {
        const i32 far = (j * 256 + (still ? 0 : beat * 3 / 2)) & 1023, r = 50 + far * (kind == Whale ? 700 : kind == Frog ? 280 : 420) / 1024, live = loud * (1024 - far) / 1024;
        put_node(kG + static_cast<u32>(j), X(kFromX[kind]) + (kind == Insect || kind == Frog ? 0 : far * 420 / 1024), Y(kFromY[kind]) - a.hook * far / 200, r * 128 / 50, r * 128 / 50, live > 90 ? heat(60 + live / 7) : 0, false);
    }
    for (i32 j = 0; j < 10; ++j) {                                   // its syllables, one after another
        const bool sings = j % (a.on + a.off) < a.on || a.on + a.off > 10, here = on && syl % 10 == j;
        dot(2 + static_cast<u32>(j), 3800 + j * 86, 620 - (sings ? a.hook * 4 : 0), here ? 20 + loud / 40 : sings ? 14 : 7, here ? 13 : sings ? heat(170) : 1);
    }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[sp]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
