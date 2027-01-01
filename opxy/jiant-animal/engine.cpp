// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "core.h"
#include <opxy_generated/jiantanimal/parameters.hpp>

// Twenty-four animals, none of them a sample: a small body, and a call of syllables. The sound is JIANT 0piZ's own, for the OP-Z; here with more of it on knobs.
namespace jiantanimal {
inline void start(Voice& voice, Shared&, opxy::u32) { voice.struck = 0; voice.still = 0; }
inline void initialize(Voice& voice, Shared& shared, opxy::u32 owner) {
    dsp::clear(&voice.sound, sizeof(voice.sound));
    voice.sound.track_gain = 0x40000000;
    voice.sound.seed = 0x2545f491u + owner * 7919u;
    voice.owner = owner;
    start(voice, shared, owner);
}
inline void destroy(Voice&, Shared&, opxy::u32) {}

inline void render(Voice& voice, Shared&, opxy::u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch pitch) {
    const dsp::Panel panel(parameters, opxy::Transport{1200u, 0u, false});
    opxy::u32 increment = pitch[opxy::block_frames - 1];
    if (increment > 0x1fffffffu) increment = 0x1fffffffu;
    if (!voice.struck) {
        // the key it is, from its pitch
        const opxy::i32 zeros = __builtin_clz(increment | 1u);
        const opxy::i32 octave = (31 - zeros) * 65536 + static_cast<opxy::i32>(((increment << zeros) & 0x7fffffffu) >> 15) - 24 * 65536 - 33800;
        dsp::strike(&voice.sound, dsp::clampi(60 + ((octave * 12 + 32768) >> 16), 0, 127), 100);
        voice.struck = 1;
    }
    dsp::play(output, increment, &voice.sound, panel);
    // what stands still is taken out, and half scale is the most that leaves
    opxy::i32 still = voice.still;
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        still += (output[i] - still) >> 9;
        output[i] = dsp::clampi(output[i] - still, -0x3fffffff, 0x3fffffff);
    }
    voice.still = still;
}
}
