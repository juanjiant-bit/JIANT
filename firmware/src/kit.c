/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) the kit's side of the sequencer, kept from DRUM-X (eng_drum.c) for DRUM-S: the 8 lanes and their GM
 * notes, the DRUM grid (a step's lane hits), the groups' and lanes' mutes, the kit's octaves (REPEAT, TOUCH). A track
 * is a kit while its engine is ENGI_DRUM (10): DRUM-S takes that number, and every page of the grid comes back with it.
 * Until then no track is one; the grid's code stays, the sound is DRUM-S's to make. */
enum { DV_KICK, DV_SNARE, DV_CLAP, DV_HATC, DV_HATO, DV_TOM, DV_RIM, DV_BELL, DV_NLANE };   /* the kit's lanes */
/* The group mutes (JIANT): KICK (the kick), SNARE (snare and clap), HAT (both hats), PERCS (tom, rim, bell), on every
 * DRUM track. A section's (project.c keeps them with its DRUM-X kit, the song stages them); set live on the
 * GLO layer (ui_layer.c). A muted group's new hits do not sound (voice.c trk_note_on); what rings when it is muted
 * fades out (drum_render: DXG_FADE blocks, ~5 ms, no click), then ends */
enum { DXG_KICK = 1, DXG_SNARE = 2, DXG_HAT = 4, DXG_PERC = 8, DXG_ALL = 15 };
static const uint8_t DXG_LANE[DV_NLANE] = {DXG_KICK, DXG_SNARE, DXG_SNARE, DXG_HAT, DXG_HAT, DXG_PERC, DXG_PERC, DXG_PERC};
#define DXG_FADE (256u / CTL)
/* .. and each sound's own mute (EDIT held + black keys 1..8 on a DRUM track, ui_layer.c): bit 8 + lane */
#define DXM_LANE(l) (1u << (8u + (l)))
#define DXM_ALL 0xFF0Fu
static volatile uint16_t dx_mute;                       /* DXG_* groups | DXM_LANE lanes */
static void dx_mute_set(uint32_t m) { dx_mute = (uint16_t)(m & DXM_ALL); }
static int dx_lane_muted(uint32_t l) { return (DXG_LANE[l & 7u] & dx_mute) || (dx_mute & DXM_LANE(l & 7u)); }


/* General MIDI notes 35..81 -> the lane (DV_*) and semitones from its pitch */
static const int8_t DRUM_GM[47][2] = {
    {DV_KICK, -2}, {DV_KICK, 0}, {DV_RIM, 0}, {DV_SNARE, 0}, {DV_CLAP, 0}, {DV_SNARE, 2},             /* 35 */
    {DV_TOM, -7}, {DV_HATC, 0}, {DV_TOM, -4}, {DV_HATC, -2}, {DV_TOM, 0}, {DV_HATO, 0},               /* 41 */
    {DV_TOM, 3}, {DV_TOM, 5}, {DV_BELL, 0}, {DV_TOM, 8}, {DV_BELL, -3}, {DV_BELL, 2},                 /* 47 */
    {DV_BELL, 5}, {DV_HATC, 5}, {DV_BELL, 4}, {DV_BELL, 0}, {DV_BELL, 1}, {DV_RIM, -12},              /* 53 */
    {DV_BELL, -2}, {DV_TOM, 10}, {DV_TOM, 7}, {DV_TOM, 5}, {DV_TOM, 5}, {DV_TOM, 0},                  /* 59 */
    {DV_TOM, 10}, {DV_TOM, 7}, {DV_BELL, 7}, {DV_BELL, 3}, {DV_HATC, 3}, {DV_HATC, 7},                /* 65 */
    {DV_RIM, 7}, {DV_RIM, 5}, {DV_HATC, -4}, {DV_HATC, -6}, {DV_RIM, 0}, {DV_RIM, -4},                /* 71 */
    {DV_RIM, -7}, {DV_TOM, 12}, {DV_TOM, 8}, {DV_BELL, 12}, {DV_BELL, 12},                            /* 77 */
};
static uint32_t drum_gm_ix(uint32_t note) { return (note >= 35u && note <= 81u ? note : 36u + (note + 120u - 36u) % 12u) - 35u; }

/* (JIANT 0.8.5) the octaves of the kit. OCT 0, where the keys play the GM map (key 7 the kick, 36), is the kit as it
 * always was. The other octaves play the same sounds on the same keys (drum_keys: OCT no longer moves the notes).
 * Above, repeated in time while held (seq.c dxo_tick; p1, as main 0.9.13 / 0.9.17: twice over half as fast, x2 at
 * OCT +1 already too fast to play): OCT +1 the hit every other step (REPEAT 1/2), +2 once a step (REPEAT: a roll at the
 * step rate), +3 x2 a step (RATCHET x2); recorded as the hit on each step entered while held (+1 every other one) and,
 * at +3, its lane's x2 (seq.c rec_lmode). Below, each hit with a
 * TOUCH (drum_lane_t.dm; the step's TOUCH component, core.h CP_TOUCH, when recorded): OCT -1 SHORT (half the decay),
 * -2 GHOST (short, darker, at ~45 % of its level: a ghost note), -3 FLAM (a soft grace hit, then the hit itself
 * DXO_FLAM later, ~20 ms whatever the tempo). MIDI keeps the GM map on 35..81, as ever; the notes around it, which
 * played their octave of 36..47 plain, are those octaves' bands: 23..34 -1, 11..22 -2, 0..10 -3, 82..93 +1, 94..105
 * +2, 106..127 +3, each by its pitch class (84 the kick REPEAT 1/2, 24 the kick SHORT). dx_in_tch: a live hit's TOUCH,
 * track_t.dtch: a step's */
static const uint8_t DXO_RAT[4] = {1, 1, 1, 2};          /* OCT 0 +1 +2 +3: hits a step (p1, main 0.9.13 / 0.9.17: was 1 2 4
                                                          * 8; +1 every other step: seq.c dxo_t.half) */
static const int8_t DXO_DEC[4] = {0, -14, -14, 0};       /* TOUCH 0..3: on DECAY (14: half the decay time, dx_tau) */
static const int8_t DXO_TON[4] = {0, 0, -24, 0};         /* .. on TONE (COLOR: the lane's filter, its drive) and
                                                          * (V10.6q) on NOISE (a ghost's click softer too) */
static const uint8_t DXO_VEL[4] = {128, 128, 58, 58};    /* .. on the velocity, /128 (FLAM: its grace hit's) */
#define DXO_FLAM ((FS * 20u / 1000u + CTL / 2u) / CTL)   /* FLAM: blocks from the grace hit to the hit (~20 ms) */
static uint8_t dx_in_tch, dx_in_rat;                     /* the live note's TOUCH / RATCH (seq.c dxo_on; 0 none) */
static int32_t drum_oct_of(uint32_t note)                /* a MIDI note's octave of the kit */
{
    if (note >= 35u && note <= 81u)
        return 0;
    if (note < 35u)
        return -(int32_t)((35u - note + 11u) / 12u);
    return note >= 106u ? 3 : note >= 94u ? 2 : 1;
}
static uint32_t drum_oct_base(uint32_t note) { return 36u + (note + 120u - 36u) % 12u; }   /* .. its sound (36..47) */
/* the MIDI note of key note at octave o (MIDI OUT): its band's note of the same pitch class (DRUM_GM's 48..55 are
 * their pitch class there) */
static uint32_t drum_oct_note(uint32_t note, int32_t o)
{
    int32_t lo, hi, n;
    if (!o)
        return note;
    lo = o > 0 ? 82 + 12 * (o > 3 ? 2 : o - 1) : o == -1 ? 23 : o == -2 ? 11 : 0;
    hi = o > 2 ? 127 : o == -3 ? 10 : lo + 11;
    n = lo + (((int32_t)drum_oct_base(note) - lo) % 12 + 12) % 12;
    return (uint32_t)(n > hi ? n - 12 >= 0 ? n - 12 : 11 : n);
}
static const char *drum_oct_name(int32_t o)              /* what OCT does on a DRUM track (ui_input.c) */
{
    static const char N[] = "FLAM\0" "GHOST\0" "SHORT\0" "KIT\0" "REPEAT 1/2\0" "REPEAT\0" "RATCHET x2";   /* (V10.8.71: packed, str_nth) */
    return str_nth(N, (unsigned)(clamp(o, -3, 3) + 3));
}

/* ----------------------------------------------------- the grid's lanes --- */
/* A step's lane hits (step_t.hit / acc, the DRUM grid: SEQ > STEP on a DRUM track) play these GM notes, on any
 * engine: DRUM strikes its lanes, a synth plays the pitches. Each is the designed pitch of
 * its lane (st 0 in DRUM_GM) */
static const uint8_t DRUM_LANE_NOTE[NLANE] = {36, 38, 39, 42, 46, 45, 37, 56};

/* the lane a note strikes */
static uint32_t drum_lane(uint32_t note) { return (uint32_t)DRUM_GM[drum_gm_ix(note)][0]; }

/* Extended note namespace is active only on an opted-in DRUM track. GM 35..81
 * remains unchanged. 0..12 are chromatic kick, 13..26 chromatic tom; twelve
 * per-hit effect sounds use 27..34 and 82..85. Other upper notes are live
 * performance controls, expanded into ordinary, recordable GM hits by seq.c. */
/* (V10.7.10, the owner, after a user's "everything seems to have delay": these hits sent their sound full to the
 * delay (DXF_DLY: 63 of 63, the project's DLY bus) or the reverb (DXF_REV) whatever the track's FX; now timbre
 * variants only, the kit's own SENDs as any hit. The same twelve in the same order: CLAP and HAT OP the plain hit) */
#define DXF_LONG 32u
#define DXF_FB 64u
#define DXF_FOLD 128u
#define DXF_NOISE 256u
static const uint16_t DX_EXT_FX[12] = {
    DV_KICK|DXF_LONG, DV_SNARE|DXF_LONG, DV_CLAP,
    DV_HATC|DXF_FB|DXF_FOLD, DV_HATO|DXF_LONG, DV_TOM|DXF_LONG|DXF_FB,
    DV_RIM|DXF_FB, DV_BELL|DXF_LONG, DV_KICK|DXF_FB|DXF_LONG,
    DV_SNARE|DXF_NOISE, DV_TOM|DXF_LONG|DXF_FB|DXF_FOLD, DV_BELL|DXF_FB|DXF_LONG
};
/* P_DKEYMODE: 0 CLASSIC, 1 EXTENDED (the default: ui.c set_engine_of), its -1 octave KICK 0..12 / TOM 13..26; 2..9
 * EXTENDED, the -1 octave's 27 keys one lane's chromatic run (lane v - 2: 9 the BELL, the cowbell's melodies), 13 its
 * own pitch. The track's value: a recorded 0..26 note plays back on the same lane at the same pitch */
static uint32_t drum_ext(const track_t *t) { return t->p[P_DKEYMODE] >= 1; }
static int32_t drum_chrom(const track_t *t) { return t->p[P_DKEYMODE] - 2; }   /* (< 0: the KICK / TOM split) */
static const char *drum_lane_name(const track_t *t, uint32_t l);
static const char *drum_oct_label(const track_t *t, int32_t o)
{
    if(drum_ext(t)) {
        static const char names[] = "FLAM\0" "FX KIT\0" "KICK / TOM\0" "KIT\0" "FILLS\0" "RATCH SETS\0" "RATCH SETS";   /* (V10.8.71: packed, str_nth) */
        static char b[12];
        if (o == -1 && drum_chrom(t) >= 0) {
            str_cpy(b, drum_lane_name(t, (uint32_t)drum_chrom(t)), 6);
            str_cat(b, " CHROM", 7);
            return b;
        }
        return str_nth(names, (unsigned)(clamp(o,-3,3)+3));
    }
    return drum_oct_name(o);
}
static uint32_t drum_fx_note(uint32_t k) { k %= 12u; return k < 8u ? 27u+k : 82u+k-8u; }
static uint32_t drum_fx_id(uint32_t note) { return note>=27u&&note<=34u ? note-26u : note>=82u&&note<=85u ? note-73u : 0u; }
static uint32_t drum_note_lane(const track_t *t, uint32_t note)
{
    uint32_t fx = drum_ext(t) ? drum_fx_id(note) : 0u;
    if (drum_ext(t) && note < 27u) return drum_chrom(t) >= 0 ? (uint32_t)drum_chrom(t) & 7u : note < 13u ? DV_KICK : DV_TOM;
    return fx ? DX_EXT_FX[fx-1u]&7u : drum_lane(note);
}

/* a note of a muted group (dx_mute): voice.c trk_note_on drops it */
static int drum_muted(uint32_t note) { return dx_lane_muted(drum_lane(note)); }
static int drum_muted_t(const track_t *t, uint32_t note) { return dx_lane_muted(drum_note_lane(t,note)); }

/* the lane's name (5 characters at most) */
static const char *drum_lane_name(const track_t *t, uint32_t l)
{
    (void)t;                                            /* (V10.8.74: KICK .. BELL, KEY MAP's own names: core.h PNE) */
    return str_nth((const char *)N_DKEYMODE, 2u + (l & (NLANE - 1u)));
}
/* .. in two letters, the drum machine way (the grid's lane column) */
static const char *drum_lane_abbr(const track_t *t, uint32_t l)
{
    static const char N[] = "BD\0" "SD\0" "CP\0" "CH\0" "OH\0" "TM\0" "RS\0" "CB";   /* (V10.8.74: packed, str_nth) */
    (void)t;
    return str_nth(N, l & (NLANE - 1u));
}

/* the lanes step s strikes: its hits, and its notes on their lanes (a NOTE step only) */
static __attribute__((noinline)) uint32_t step_lanes_of(const track_t *t, const step_t *s)
{
    uint32_t m = 0, i;
    if (s->time != ST_NOTE)
        return 0;
    for (i = 0; i < s->n && i < 4u; i++)
        m |= 1u << (t&&t->engine==ENGI_DRUM?drum_note_lane(t,s->note[i]):drum_lane(s->note[i]));
    return m | s->hit;
}

/* .. and which of them are accented */
static uint32_t step_lanes(const step_t *s) {return step_lanes_of(0,s);}
static __attribute__((noinline)) uint32_t step_accents_of(const track_t *t,const step_t *s)
{return s->flags&SF_ACCENT?step_lanes_of(t,s):s->acc&step_lanes_of(t,s);}
static uint32_t step_accents(const step_t *s) { return step_accents_of(0,s); }

/* a step's notes that are a lane's note become that lane's hits (the same note, the same velocity: nothing
 * sounds different). Other notes (a low tom 41, a crash 49) stay notes, shown on their lane. A step accent
 * of a step left with hits only becomes the hits' accents. Pattern loads into a DRUM track, projects of
 * before the grid, the grid's edits */
static void step_to_grid(step_t *s)
{
    uint32_t i, k = 0;
    if (s->time != ST_NOTE)
        return;
    for (i = 0; i < s->n && i < 4u; i++) {
        uint32_t l = drum_lane(s->note[i]);
        if (s->note[i] == DRUM_LANE_NOTE[l])
            s->hit |= (uint8_t)(1u << l);
        else
            s->note[k++] = s->note[i];
    }
    for (i = k; i < 4u; i++)
        s->note[i] = 0;
    s->n = (uint8_t)k;
    if (!k && (s->flags & SF_ACCENT)) {
        s->acc |= s->hit;
        s->flags &= (uint8_t)~SF_ACCENT;
    }
}

/* Different GM pitches on a lane share its one sounding voice: (EAR) DRUM-S's to say */
static voice_t *drum_reuse(track_t *t, uint32_t note) { (void)t; (void)note; return 0; }
